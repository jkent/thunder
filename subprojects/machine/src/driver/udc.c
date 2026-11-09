/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <errno.h>
#include <stdalign.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "arm.h"
#include "cache.h"
#include "driver/timer.h"
#include "driver/udc.h"
#include "io.h"
#include "irq.h"
#include "mach/udc.h"
#include "macros.h"

#include "FreeRTOS.h"
#include "queue.h"


#define EP_COUNT 3

#define call_gadget_event(fn, ...) ({ \
    int ret = -ENOSYS; \
    if (udc.gadget && udc.gadget->event.fn) { \
        ret = udc.gadget->event.fn(udc.gadget, ##__VA_ARGS__); \
    } \
    ret; \
})

#define get_gadget_desc(name) ({ \
    void *_desc = NULL; \
    if (udc.gadget && udc.gadget->desc.name) { \
        _desc = (void *)udc.gadget->desc.name; \
    } \
    _desc; \
})

typedef enum ep0_state ep0_state_t;
typedef enum event_type event_type_t;
typedef struct event event_t;
typedef struct ep ep_t;
typedef struct udc udc_t;

enum event_type {
    EVENT_VBUS,
    EVENT_RESET,
    EVENT_SUSPEND,
    EVENT_SETUP,
    EVENT_DONE,
};

enum ep0_state {
    EP0_STATE_IDLE,
    EP0_STATE_OUT,
    EP0_STATE_IN,
    EP0_STATE_STATUS_OUT,
    EP0_STATE_STATUS_IN,
};

struct event {
    event_type_t type;
    union {
        struct {
            bool state;
        } vbus;
        struct {
            /* no arguments */
        } reset;
        struct {
            bool state;
        } suspend;
        struct {
            struct usb_setup_packet packet;
        } setup;
        struct {
            udc_xfer_t *xfer;
        } done;
    };
};

struct ep {
    int ep;
    int size;
    udc_xfer_t *xfer;
    const struct usb_ep_descriptor *desc;
    bool halted;
};

struct udc {
    QueueHandle_t queue;
    udc_gadget_t *gadget;
    alignas(2) struct usb_setup_packet setup;
    ep_t ep[EP_COUNT];
    udc_speed_t speed;
    uint16_t status;
    uint8_t address;
    uint8_t config;
    ep0_state_t ep0_state;
    bool vbus;
};

static udc_t udc;

#include "udc_ch9.c.h"


/******************************************************************************/
/* Transfers */

static void done(int ep_idx, int status)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    udc_xfer_t *xfer = udc.ep[ep_idx].xfer;
    if (xfer == NULL) {
        return;
    }

    xfer->status = status;
    udc.ep[ep_idx].xfer = xfer->next;
    event_t event = {
        .type = EVENT_DONE,
    };
    event.done.xfer = xfer;
    xQueueSendFromISR(udc.queue, &event, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

static void nuke(int ep, int status)
{
    int ep_idx = USB_EP_GET_IDX(ep);
    if (ep_idx >= EP_COUNT) {
        return;
    }
    udc_xfer_t *xfer;

    IRQN_CRITICAL_BEGIN(IRQN_UDC);

    while ((xfer = udc.ep[ep_idx].xfer) != NULL) {
        xfer->status = status;
        udc.ep[ep_idx].xfer = xfer->next;
        if (xfer->complete) {
            xfer->complete(udc.gadget, xfer);
        }
    }

    IRQN_CRITICAL_END(IRQN_UDC);
}

static void set_ep_stall(int ep_idx, bool value)
{
    if (value) {
        if (ep_idx == 0) {
            io_setbits16(UDC_BASE + UDC_EP0CR, UDC_EP0CR_ESS);
        } else {
            io_write16(UDC_BASE + UDC_IR, ep_idx);
            io_setbits16(UDC_BASE + UDC_ECR, UDC_ECR_ESS);
        }
    } else {
        if (ep_idx == 0) {
            io_write16(UDC_BASE + UDC_EP0SR, UDC_EP0SR_SHT);
            io_clrbits16(UDC_BASE + UDC_EP0CR, UDC_EP0CR_ESS);
            io_write16(UDC_BASE + UDC_EP0SR, UDC_EP0SR_SHT);
        } else {
            io_write16(UDC_BASE + UDC_IR, ep_idx);
            io_clrsetbits16(UDC_BASE + UDC_ECR, UDC_ECR_INPKTHLD | UDC_ECR_OUTPKTHLD | UDC_ECR_ESS,
                    UDC_ECR_FLUSH);
            io_write16(UDC_BASE + UDC_ESR, UDC_ESR_FFS | UDC_ESR_FSC);
            io_write16(UDC_BASE + UDC_EIR, BIT(ep_idx));
        }
    }
}

static size_t fifo_write(int ep_idx, const void *buf, size_t len)
{
    uintptr_t fifo = UDC_BR(ep_idx);
    size_t bytes_written = 0;
    bool fifo_empty;
    uint16_t word;

    io_write16(UDC_BASE + UDC_IR, ep_idx);

    fifo_empty = !UDC_ESR_PSIF(io_read16(UDC_BASE + UDC_ESR));
    if (ep_idx != 0 && !fifo_empty) {
        return 0;
    }

    if (len > udc.ep[ep_idx].size) {
        len = udc.ep[ep_idx].size;
    }

    io_write16(UDC_BASE + UDC_BWCR, len);
    if (len == 0) {
        return 0;
    }

    if (unlikely((uintptr_t) buf & 1)) {
        while (len > 1) {
            word = *(uint8_t *) buf++;
            word |= *(uint8_t *) buf++;
            io_write16(UDC_BASE + fifo, word);
            bytes_written += 2;
            len -= 2;
        }
    } else {
        while (len > 1) {
            io_write16(UDC_BASE + fifo, *(uint16_t *) buf);
            buf += 2;
            bytes_written += 2;
            len -= 2;
        }
    }

    if (len) {
        word = *(uint16_t *) buf;
        io_write16(UDC_BASE + fifo, word);
        bytes_written++;
    }

    return bytes_written;
}

static size_t fifo_read(int ep_idx, void *buf, size_t len)
{
    uintptr_t fifo = UDC_BR(ep_idx);
    size_t bytes_read = 0;
    size_t fifo_count;
    bool fifo_empty, flush = false;
    uint16_t word;

    io_write16(UDC_BASE + UDC_IR, ep_idx);

    fifo_empty = !UDC_ESR_PSIF(io_read16(UDC_BASE + UDC_ESR));
    if (ep_idx != 0 && fifo_empty) {
        return 0;
    }

    fifo_count = io_read16(UDC_BASE + UDC_BRCR) * sizeof(word);
    if (fifo_count == 0) {
        return 0;
    }

    if ((ep_idx == 0 && io_read16(UDC_BASE + UDC_EP0SR) & UDC_EP0SR_LWO) ||
            (ep_idx != 0 && io_read16(UDC_BASE + UDC_ESR) & UDC_ESR_LWO)) {
        fifo_count--;
    }

    if (len < fifo_count) {
        fifo_count = len;
        if (ep_idx != 0) {
            flush = true;
        }
    }

    if (unlikely((uintptr_t) buf & 1)) {
        while (fifo_count > 1) {
            word = io_read16(UDC_BASE + fifo);
            *(uint8_t *) buf++ = word & 0xff;
            *(uint8_t *) buf++ = word >> 8;
            bytes_read += 2;
            fifo_count -= 2;
        }
    } else {
        while (fifo_count > 1) {
            *(uint16_t *) buf = io_read16(UDC_BASE + fifo);
            buf += 2;
            bytes_read += 2;
            fifo_count -= 2;
        }
    }

    if (fifo_count) {
        word = io_read16(UDC_BASE + fifo);
        *(uint8_t *) buf = word;
        bytes_read++;
    }

    if (flush) {
        io_write16(UDC_BASE + UDC_ECR, UDC_ECR_FLUSH);
    }

    return bytes_read;
}

static bool write_xfer(udc_xfer_t *xfer)
{
    if (xfer == NULL) {
        return false;
    }
    int ep_idx = USB_EP_GET_IDX(xfer->ep);
    void *buf = xfer->buf + xfer->actual;
    size_t len = fifo_write(ep_idx, buf, xfer->length - xfer->actual);
    xfer->actual += len;
    if (xfer->actual == xfer->length) {
        if (len >= udc.ep[ep_idx].size && xfer->zero) {
            return false;
        }
        done(ep_idx, 0);
        return true;
    }
    return false;
}

static bool read_xfer(udc_xfer_t *xfer)
{
    if (xfer == NULL) {
        return false;
    }
    int ep_idx = USB_EP_GET_IDX(xfer->ep);
    void *buf = xfer->buf + xfer->actual;
    size_t len = fifo_read(ep_idx, buf, xfer->length - xfer->actual);
    xfer->actual += len;
    bool is_short = len < udc.ep[ep_idx].size;
    if (len == 0 && xfer->actual == 0) {
        return false;
    }
    if (is_short || xfer->actual == xfer->length) {
        done(ep_idx, 0);
        return true;
    }
    return false;
}

static bool recv_setup(void)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    event_t event = {
        .type = EVENT_SETUP,
    };
    fifo_read(0, &event.setup.packet, 8);
    xQueueSendFromISR(udc.queue, &event, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    if (usb_reqtype_is_to_device(&event.setup.packet)) {
        udc.ep[0].ep = USB_EP_DIR_OUT;
    } else {
        udc.ep[0].ep = USB_EP_DIR_IN;
    }
    if (event.setup.packet.wLength > 0) {
        io_clrbits16(UDC_BASE + UDC_EIER, BIT(0));
        io_setbits16(UDC_BASE + UDC_EIR, BIT(0));
        if (usb_reqtype_is_to_device(&event.setup.packet)) {
            udc.ep0_state = EP0_STATE_OUT;
        } else {
            udc.ep0_state = EP0_STATE_IN;
        }
        return true;
    }
    if (usb_reqtype_is_to_host(&event.setup.packet)) {
        udc.ep0_state = EP0_STATE_STATUS_IN;
    }
    return false;
}


/******************************************************************************/
/* Interrupt dispatching */

static void ep0_irq_handler(void)
{
    uint16_t ep0sr = io_read16(UDC_BASE + UDC_EP0SR);

    while (ep0sr & (UDC_EP0SR_TST | UDC_EP0SR_RSR)) {
        udc_xfer_t *xfer = udc.ep[0].xfer;

        while (unlikely(ep0sr & UDC_EP0SR_SHT)) {
            io_clrbits16(UDC_BASE + UDC_EP0CR, UDC_EP0CR_ESS);
            io_write16(UDC_BASE + UDC_EP0SR, UDC_EP0SR_SHT);
        }

        if (ep0sr & UDC_EP0SR_TST) {
            io_write16(UDC_BASE + UDC_EP0SR, UDC_EP0SR_TST);
            switch (udc.ep0_state) {
            case EP0_STATE_IN:
                if (write_xfer(xfer)) {
                    udc.ep0_state = EP0_STATE_STATUS_IN;
                }
                break;

            case EP0_STATE_STATUS_IN:
                fifo_write(0, NULL, 0);
            case EP0_STATE_STATUS_OUT:
            default:
                udc.ep0_state = EP0_STATE_IDLE;
                break;
            }
        }

        if (ep0sr & UDC_EP0SR_RSR) {
            switch (udc.ep0_state) {
            case EP0_STATE_IDLE:
                if (recv_setup()) {
                    return;
                }
                io_write16(UDC_BASE + UDC_EP0SR, UDC_EP0SR_RSR);
                break;

            case EP0_STATE_OUT:
                if (read_xfer(xfer)) {
                    udc.ep0_state = EP0_STATE_STATUS_OUT;
                }
                io_write16(UDC_BASE + UDC_EP0SR, UDC_EP0SR_RSR);
                break;

            case EP0_STATE_STATUS_IN:
            case EP0_STATE_STATUS_OUT:
            default:
                udc.ep0_state = EP0_STATE_IDLE;
                break;
            }
        }

        ep0sr = io_read16(UDC_BASE + UDC_EP0SR);
    }
}

static void ep_irq_handler(int ep)
{
    int ep_idx = USB_EP_GET_IDX(ep);
    udc_xfer_t *xfer = udc.ep[ep_idx].xfer;

    io_write16(UDC_BASE + UDC_IR, ep_idx);
    uint16_t status = io_read16(UDC_BASE + UDC_ESR);

    /* ISO FIFO underflow */
    if (unlikely(status & UDC_ESR_FUDR)) {
        io_write16(UDC_BASE + UDC_ESR, UDC_ESR_FUDR);
    }

    /* ISO FIFO overflow */
    if (unlikely(status & UDC_ESR_FOVF)) {
        io_write16(UDC_BASE + UDC_ESR, UDC_ESR_FOVF);
    }

    /* FIFO flushed */
    if (unlikely(status & UDC_ESR_FFS)) {
        io_write16(UDC_BASE + UDC_ESR, UDC_ESR_FFS);
    }

    /* Data IN */
    if (status & UDC_ESR_TPS) {
        io_write16(UDC_BASE + UDC_ESR, UDC_ESR_TPS);
        write_xfer(xfer);
    }

    /* Data OUT */
    if (status & UDC_ESR_RPS) {
        if (udc.ep[ep_idx].halted) {
            udc_ep_set_halt(ep, false);
            io_setbits16(UDC_BASE + UDC_ECR, UDC_ECR_FLUSH);
        }

        read_xfer(xfer);
        io_write16(UDC_BASE + UDC_ESR, UDC_ESR_RPS);
    }

    io_write16(UDC_BASE + UDC_EIR, BIT(ep_idx));
}

static void irq_handler(void *arg)
{
    (void) arg;

    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    uint16_t saved_idx = io_read16(UDC_BASE + UDC_IR);

    uint16_t eir = io_read16(UDC_BASE + UDC_EIR);
    uint16_t ssr = io_read16(UDC_BASE + UDC_SSR);
    io_write16(UDC_BASE + UDC_SSR, ssr);
    uint16_t tr = io_read16(UDC_BASE + UDC_TR);
    io_write16(UDC_BASE + UDC_TR, tr);

    if (ssr & UDC_SSR_HFRES) {
        event_t event = {
            .type = EVENT_RESET,
        };
        xQueueSendFromISR(udc.queue, &event, &xHigherPriorityTaskWoken);
        nuke(0, -ECONNRESET);
        io_write16(UDC_BASE + UDC_EP0SR, UDC_EP0SR_TST);
        udc.ep[0].size = 8;
        io_write16(UDC_BASE + UDC_IR, 0);
        io_write16(UDC_BASE + UDC_MPR, udc.ep[0].size);
        udc.address = 0;
        udc.ep0_state = EP0_STATE_IDLE;
        for (int ep_idx = 1; ep_idx < EP_COUNT; ep_idx++) {
            nuke(ep_idx, -ECONNRESET);
        }
    }

    if (ssr & UDC_SSR_SDE) {
        struct usb_device_descriptor *desc;
        udc.ep[0].size = 64;
        if (ssr & UDC_SSR_HSP) {
            udc.speed = UDC_SPEED_HIGH;
            desc = get_gadget_desc(hs_dev_desc);
        } else {
            udc.speed = UDC_SPEED_FULL;
            desc = get_gadget_desc(fs_dev_desc);
        }
        if (desc) {
            udc.ep[0].size = desc->bMaxPacketSize0;
        }
        io_write16(UDC_BASE + UDC_IR, 0);
        io_write16(UDC_BASE + UDC_MPR, udc.ep[0].size);
    }

    if (ssr & (UDC_SSR_VBUSOFF | UDC_SSR_VBUSON)) {
        if (udc.vbus == !(io_read16(UDC_BASE + UDC_TR) & UDC_TR_VBUS)) {
            udc.vbus = !udc.vbus;
            event_t event = {
                .type = EVENT_VBUS,
                .vbus.state = udc.vbus,
            };
            xQueueSendFromISR(udc.queue, &event, &xHigherPriorityTaskWoken);
        }
    }

    if (ssr & UDC_SSR_HFSUSP) {
        event_t event = {
            .type = EVENT_SUSPEND,
            .suspend.state = true,
        };
        xQueueSendFromISR(udc.queue, &event, &xHigherPriorityTaskWoken);
    }

    if (ssr & UDC_SSR_HFRES) {
        event_t event = {
            .type = EVENT_SUSPEND,
            .suspend.state = false,
        };
        xQueueSendFromISR(udc.queue, &event, &xHigherPriorityTaskWoken);
    }

    if (eir & BIT(0)) {
        io_write16(UDC_BASE + UDC_EIR, BIT(0));
        ep0_irq_handler();
    }

    for (int ep_idx = 1; ep_idx < EP_COUNT; ep_idx++) {
        if (eir & BIT(ep_idx)) {
            io_write16(UDC_BASE + UDC_EIR, BIT(ep_idx));
            ep_irq_handler(ep_idx);
        }
    }

    io_write16(UDC_BASE + UDC_IR, saved_idx);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

static void recv_event(const event_t *event)
{
    switch (event->type) {
    case EVENT_VBUS:
        call_gadget_event(vbus, event->vbus.state);
        break;

    case EVENT_RESET:
        call_gadget_event(reset);
        break;

    case EVENT_SUSPEND:
        call_gadget_event(suspend, event->suspend.state);
        break;

    case EVENT_SETUP:
        if (call_gadget_event(setup, &event->setup.packet) > 0) {
            break;
        }

        if (event->setup.packet.RequestType.type == USB_REQTYPE_TYPE_STANDARD) {
            if (ch9_std_handler(&event->setup.packet)) {
                break;
            }
        }
        break;

    case EVENT_DONE:
        if (event->done.xfer->complete) {
            event->done.xfer->complete(udc.gadget, event->done.xfer);
        }
        break;
    }
}


/******************************************************************************/
/* UDC API */

void udc_enable(udc_gadget_t *gadget)
{
    udc.queue = xQueueCreate(16, sizeof(event_t));
    udc.gadget = gadget;

    // enable clock
    io_write32(UDC_BASE + UDC_CLKGEN, UDC_CLKGEN_CLKDIV(0) |
            UDC_CLKGEN_CLKSRCSEL_EXT);
    io_write32(UDC_BASE + UDC_CLKENB, UDC_CLKENB_PCLKMODE |
            UDC_CLKENB_CLKGENENB | UDC_CLKENB_ALWAYS);

    // turn off the PHY and VBUS sense
    io_clrbits16(UDC_BASE + UDC_USERTEST, UDC_USERTEST_VBUSENB);
    io_setbits16(UDC_BASE + UDC_PCR, UDC_PCR_PCE);
    mdelay(25);

    // enable Device interrupts
    io_setbits16(UDC_BASE + UDC_SCR, UDC_SCR_HRESE      // reset int
                                   | UDC_SCR_HSUSPE     // suspend int
                                   | UDC_SCR_RRDE       // reverse read data
                                   | UDC_SCR_SPDEN      // speed detect int
                                   | UDC_SCR_VBUSONEN   // vbus rising int
                                   | UDC_SCR_VBUSOFFEN);// vbus falling int

    // clear ep0 interrupt and enable the ep0 interrupt
    io_write16(UDC_BASE + UDC_EIR, BIT(0));
    io_setbits16(UDC_BASE + UDC_EIER, BIT(0));

    // turn on the PHY and VBUS sense
    io_clrbits16(UDC_BASE + UDC_PCR, UDC_PCR_PCE);
    io_setbits16(UDC_BASE + UDC_USERTEST, UDC_USERTEST_VBUSENB);

    irq_register(IRQN_UDC, irq_handler, NULL);
    irq_enable(IRQN_UDC);
}

void udc_disable(void)
{
    // turn off the PHY and VBUS sense
    io_clrbits16(UDC_BASE + UDC_USERTEST, UDC_USERTEST_VBUSENB);
    io_setbits16(UDC_BASE + UDC_PCR, UDC_PCR_PCE);

    // delete event queue and turn off interrupts
    vQueueDelete(udc.queue);
    irq_disable(IRQN_UDC);
    io_write16(UDC_BASE + UDC_EIER, 0);
    io_write16(UDC_BASE + UDC_EIR, 0xFFFF);
    io_write16(UDC_BASE + UDC_SCR, UDC_SCR_RRDE);
}

void udc_task(TickType_t ticks)
{
    event_t event;

    if (xQueueReceive(udc.queue, &event, ticks)) {
        recv_event(&event);
        while (xQueueReceive(udc.queue, &event, 0)) {
            recv_event(&event);
        }
    }
}

void udc_set_self_powered(bool self_powered)
{
    if (self_powered) {
        udc.status |= USB_GET_STATUS_SELF_POWERED;
    } else {
        udc.status &= ~USB_GET_STATUS_SELF_POWERED;
    }
}

void udc_set_remote_wakeup(bool remote_wakeup)
{
    if (remote_wakeup) {
        udc.status |= USB_GET_STATUS_REMOTE_WAKEUP;
    } else {
        udc.status &= ~USB_GET_STATUS_REMOTE_WAKEUP;
    }
}


/******************************************************************************/
/* Endpoint API */

int udc_ep_set_halt(int ep, bool value)
{
    int ep_idx = USB_EP_GET_IDX(ep);
    if (ep_idx < 1 || ep_idx >= EP_COUNT) {
        return -EINVAL;
    }

    IRQN_CRITICAL_BEGIN(IRQN_UDC);

    udc.ep[ep_idx].halted = value;

    io_write16(UDC_BASE + UDC_IR, ep_idx);
    size_t len = io_read16(UDC_BASE + UDC_BRCR) * sizeof(uint16_t);

    if (USB_EP_DIR_IS_IN(ep) && (udc.ep[ep_idx].xfer != NULL || len > 0)) {
        return -EAGAIN;
    }

    set_ep_stall(ep_idx, value);

    IRQN_CRITICAL_END(IRQN_UDC);

    return 0;
}

int udc_ep_enable(const struct usb_ep_descriptor *desc)
{
    int ep = desc->bEndpointAddress;
    int ep_idx = USB_EP_GET_IDX(ep);
    if (ep_idx < 1 || ep_idx >= EP_COUNT) {
        return -1;
    }

    IRQN_CRITICAL_BEGIN(IRQN_UDC);

    udc.ep[ep_idx].desc = desc;
    udc.ep[ep_idx].halted = false;

    /* disable endpoint interrupt */
    io_clrbits16(UDC_BASE + UDC_EIER, BIT(ep_idx));
    io_write16(UDC_BASE + UDC_EIR, BIT(ep_idx));

    /* reset endpoint */
    io_write16(UDC_BASE + UDC_IR, BIT(ep_idx));
    io_clrbits16(UDC_BASE + UDC_EDR, BIT(ep_idx));
    io_clrbits16(UDC_BASE + UDC_DCR, UDC_DCR_DEN);
    io_write16(UDC_BASE + UDC_ECR, UDC_ECR_TNPMF(3) | UDC_ECR_FLUSH | UDC_ECR_CDP);
    io_write16(UDC_BASE + UDC_ECR, 0);

    /* set type, direction, address and reset fifo counters */
    udc.ep[ep_idx].ep = ep;
    if (USB_EP_DIR_IS_IN(ep)) {
        io_setbits16(UDC_BASE + UDC_EDR, BIT(ep_idx));
    } else {
        io_clrbits16(UDC_BASE + UDC_EDR, BIT(ep_idx));
    }

    io_setbits16(UDC_BASE + UDC_ECR, UDC_ECR_FLUSH);

    switch (desc->bmAttributes & USB_EP_TRANSFER_TYPE_MASK) {
    case USB_EP_TYPE_ISO:
        io_setbits16(UDC_BASE + UDC_ECR, UDC_ECR_TNPMF(3) | UDC_ECR_IME);
        break;
    case USB_EP_TYPE_BULK:
    case USB_EP_TYPE_INTERRUPT:
    default:
        io_clrbits16(UDC_BASE + UDC_ECR, UDC_ECR_IME);
        break;
    }

    udc.ep[ep_idx].size = desc->wMaxPacketSize;
    io_write16(UDC_BASE + UDC_MPR, udc.ep[ep_idx].size);

    set_ep_stall(ep, false);

    io_setbits16(UDC_BASE + UDC_ESR, UDC_ESR_FUDR   // clear FIFO underflow
                                   | UDC_ESR_FOVF   // clear FIFO overflow
                                   | UDC_ESR_OSD    // clear OUT start DMA
                                   | UDC_ESR_DTCZ   // clear dma count zero
                                   | UDC_ESR_SPT    // clear short packet
                                   | UDC_ESR_FFS    // clear fifo flushed
                                   | UDC_ESR_FSC    // clear func stall
                                   | UDC_ESR_TPS);  // clear tx packet

    /* clear endpoint interrupt */
    IRQN_CRITICAL_END(IRQN_UDC);

    return ep;
}

void udc_ep_disable(int ep)
{
    int ep_idx = USB_EP_GET_IDX(ep);
    if (ep_idx < 1 || ep_idx >= EP_COUNT) {
        return;
    }

    IRQN_CRITICAL_BEGIN(IRQN_UDC);

    udc.ep[ep_idx].desc = NULL;
    udc.ep[ep_idx].halted = true;
    nuke(ep, -ESHUTDOWN);
    io_clrbits16(UDC_BASE + UDC_EIER, BIT(ep_idx));
    io_clrbits16(UDC_BASE + UDC_ERR, BIT(ep_idx));
    io_setbits16(UDC_BASE + UDC_ERR, BIT(ep_idx));

    IRQN_CRITICAL_END(IRQN_UDC);
}

void udc_ep_queue(int ep, udc_xfer_t *xfer)
{
    int ep_idx = USB_EP_GET_IDX(ep);
    if (ep_idx >= EP_COUNT) {
        return;
    }

    xfer->actual = 0;
    xfer->ep = ep;
    xfer->status = -EINPROGRESS;
    xfer->next = NULL;

    IRQN_CRITICAL_BEGIN(IRQN_UDC);

    udc_xfer_t **list = &udc.ep[ep_idx].xfer;
    bool launch = (*list == NULL);
    while (*list) {
        list = &((*list)->next);
    }
    *list = xfer;

    if (launch) {
        if (ep_idx == 0) {
            io_write16(UDC_BASE + UDC_EP0SR, UDC_EP0SR_RSR);
            if (udc.ep0_state == EP0_STATE_IN && write_xfer(xfer)) {
                udc.ep0_state = EP0_STATE_STATUS_IN;
            }
        } else {
            io_write16(UDC_BASE + UDC_IR, BIT(ep_idx));
            if (USB_EP_DIR_IS_IN(ep)) {
                write_xfer(xfer);
            } else {
                read_xfer(xfer);
            }
        }
    }

    io_setbits16(UDC_BASE + UDC_EIER, BIT(ep_idx));

    IRQN_CRITICAL_END(IRQN_UDC);
}
