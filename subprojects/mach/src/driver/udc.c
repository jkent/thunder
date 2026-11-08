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
#include "FreeRTOS.h"
#include "queue.h"
#include "stdio.h"


#define EP_COUNT 3

#define call_gadget_event(fn, ...) ({ \
    int ret = -ENOSYS; \
    if (gadget && gadget->event.fn) { \
        ret = gadget->event.fn(gadget, ##__VA_ARGS__); \
    } \
    ret; \
})

#define call_gadget_irq(fn, ...) ({ \
    int ret = -ENOSYS; \
    if (gadget && gadget->event.irq_ ## fn) { \
        ret = gadget->event.irq_ ## fn(gadget, ##__VA_ARGS__); \
    } \
    ret; \
})

#define get_gadget_desc(name) ({ \
    void *_desc = NULL; \
    if (gadget && gadget->desc.name) { \
        _desc = (void *)gadget->desc.name; \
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
    EVENT_COMPLETE,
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
            udc_speed_t speed;
        } reset;
        struct {
            bool state;
        } suspend;
        struct {
            struct usb_setup_packet packet;
        } setup;
        struct {
            udc_xfer_t *xfer;
        } complete;
    };
};

struct ep {
    int address;
    int size;
    udc_xfer_t *queue;
    const struct usb_ep_descriptor *desc;
    bool halted;
};

struct udc {
    udc_xfer_t ep0_xfer;
    alignas(2) struct usb_setup_packet setup;
    ep_t ep[EP_COUNT];
    udc_speed_t speed;
    uint16_t status;
    uint8_t address;
    uint8_t configuration;
    ep0_state_t ep0_state;
};

static udc_t udc;
static bool vbus;
static QueueHandle_t event_queue;
static udc_gadget_t *gadget;

#include "udc_ch9.c.h"


/******************************************************************************/
/* Transfers */

static void complete(int ep_idx, int status)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    udc_xfer_t *xfer = udc.ep[ep_idx].queue;
    if (xfer == NULL) {
        return;
    }

    xfer->status = status;
    udc.ep[ep_idx].queue = xfer->next;
    event_t event = {
        .type = EVENT_COMPLETE,
    };
    event.complete.xfer = xfer;
    xQueueSendFromISR(event_queue, &event, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

static size_t fifo_bytes(int ep_idx)
{
    size_t len;

    IRQN_CRITICAL_BEGIN(IRQN_UDC);
    io_write16(UDC_BASE + UDC_IR, ep_idx);
    len = sizeof(uint16_t) * io_read16(UDC_BASE + UDC_BRCR);

    if (len > 0) {
        if (ep_idx == 0) {
            uint16_t ep0sr = io_read16(UDC_BASE + UDC_EP0SR);
            if (ep0sr & UDC_EP0SR_LWO) {
                len--;
            }
        } else {
            uint16_t esr = io_read16(UDC_BASE + UDC_ESR);
            if (esr & UDC_ESR_LWO) {
                len--;
            }
        }
    }
    IRQN_CRITICAL_END(IRQN_UDC);

    return len;
}

static void fifo_read(int ep_idx, void *buf, size_t len)
{
    uintptr_t fifo = UDC_BASE + UDC_BR(ep_idx);

    if (len == 0) {
        return;
    }

    if ((uintptr_t)buf % 2 == 0) {
        int i;
        for (i = 0; i < len - 1; i += 2) {
            *(uint16_t *)(buf + i) = io_read16(fifo);
        }
        if (len - i == 1) {
            *(uint8_t *)(buf + i) = io_read16(fifo) & 0xff;
        }
    } else {
        for (int i = 0; i < len; i += 2) {
            uint16_t word = io_read16(fifo);
            *(uint8_t *)(buf + i) = word & 0xff;
            if (likely(len - i != 1)) {
                *(uint8_t *)(buf + i + 1) = word >> 8;
            }
        }
    }
}

static void fifo_write(int ep_idx, const void *buf, size_t len)
{
    uintptr_t fifo = UDC_BASE + UDC_BR(ep_idx);

    IRQN_CRITICAL_BEGIN(IRQN_UDC);
    io_write16(UDC_BASE + UDC_IR, ep_idx);
    io_write16(UDC_BASE + UDC_BWCR, len);
    IRQN_CRITICAL_END(IRQN_UDC);

    if (len == 0) {
        return;
    }

    if ((uintptr_t)buf % 2 == 0) {
        int i;
        for (i = 0; i < len - 1; i += 2) {
            io_write16(fifo, *(uint16_t *)(buf + i));
        }
        if (len - i == 1) {
            io_write16(fifo, *(uint8_t *)(buf + i) & 0xff);
        }
    } else {
        for (int i = 0; i < len; i += 2) {
            uint16_t word = *(uint8_t *)(buf + i);
            if (likely(len - i != 1)) {
                word |= *(uint8_t *)(buf + i + 1) << 8;
            }
            io_write16(fifo, word);
        }
    }
}

static bool ep_in(int ep_idx)
{
    udc_xfer_t *xfer = udc.ep[ep_idx].queue;
    size_t len = xfer->length - xfer->actual;
    void *buf = xfer->buf + xfer->actual;

    if (len > udc.ep[ep_idx].size) {
        len = udc.ep[ep_idx].size;
    }

    fifo_write(ep_idx, buf, len);
    xfer->actual += len;
    if (xfer->actual == xfer->length) {
        if (len >= udc.ep[ep_idx].size && xfer->zero) {
            return false;
        }
        complete(ep_idx, 0);
        return true;
    }
    return false;
}

static bool ep_out(int ep_idx)
{
    udc_xfer_t *xfer = udc.ep[ep_idx].queue;
    size_t len = xfer->length - xfer->actual;
    void *buf = xfer->buf + xfer->actual;
    len = MIN(len, fifo_bytes(ep_idx));
    fifo_read(ep_idx, buf, len);
    xfer->actual += len;
    bool is_short = len < udc.ep[ep_idx].size;
    if (len == 0 && xfer->actual == 0) {
        return false;
    }
    if (is_short || xfer->actual == xfer->length) {
        complete(ep_idx, 0);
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
    xQueueSendFromISR(event_queue, &event, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    if (usb_reqtype_is_to_device(&event.setup.packet)) {
        udc.ep[0].address = USB_EP_DIR_OUT;
    } else {
        udc.ep[0].address = USB_EP_DIR_IN;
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
        while (unlikely(ep0sr & UDC_EP0SR_SHT)) {
            io_clrbits16(UDC_BASE + UDC_EP0CR, UDC_EP0CR_ESS);
            io_write16(UDC_BASE + UDC_EP0SR, UDC_EP0SR_SHT);
        }

        if (ep0sr & UDC_EP0SR_TST) {
            io_write16(UDC_BASE + UDC_EP0SR, UDC_EP0SR_TST);
            switch (udc.ep0_state) {
            case EP0_STATE_IN:
                if (ep_in(0)) {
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
                if (ep_out(0)) {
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
    if (ep_idx > EP_COUNT) {
        return;
    }

    udc_xfer_t *xfer = udc.ep[ep_idx].queue;

    if (ep_idx == 0) {
        ep0_irq_handler();
        return;
    }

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
        if (xfer) {
            ep_in(ep_idx);
        }
    }

    /* Data OUT */
    if (status & UDC_ESR_RPS) {
        if (udc_ep_is_halted(ep)) {
            udc_ep_stall(ep, true);
            io_setbits16(UDC_BASE + UDC_ECR, UDC_ECR_FLUSH);
        }

        if (xfer) {
            ep_out(ep_idx);
        }

        io_write16(UDC_BASE + UDC_ESR, UDC_ESR_RPS);
    }

    io_write16(UDC_BASE + UDC_EIR, BIT(ep_idx));
}

static void sys_irq_handler(uint16_t ssr)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    if (ssr & UDC_SSR_HFRES) {
        udc.ep0_state = EP0_STATE_IDLE;
        if (udc.speed != UDC_SPEED_NONE) {
            udc_ep_nuke(0, -ECONNRESET);
            memset(&udc, 0, sizeof(udc));
        }
        event_t event = {
            .type = EVENT_RESET,
            .reset.speed = udc.speed,
        };
        xQueueSendFromISR(event_queue, &event, &xHigherPriorityTaskWoken);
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
        if (vbus == !(io_read16(UDC_BASE + UDC_TR) & UDC_TR_VBUS)) {
            vbus = !vbus;
            event_t event = {
                .type = EVENT_VBUS,
                .vbus.state = vbus,
            };
            xQueueSendFromISR(event_queue, &event, &xHigherPriorityTaskWoken);
        }
    }

    if (ssr & UDC_SSR_HFSUSP) {
        event_t event = {
            .type = EVENT_SUSPEND,
            .suspend.state = true,
        };
        xQueueSendFromISR(event_queue, &event, &xHigherPriorityTaskWoken);
    }

    if (ssr & UDC_SSR_HFRES) {
        event_t event = {
            .type = EVENT_SUSPEND,
            .suspend.state = false,
        };
        xQueueSendFromISR(event_queue, &event, &xHigherPriorityTaskWoken);
    }

    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

static void irq_handler(void *arg)
{
    (void) arg;

    uint16_t saved_idx = io_read16(UDC_BASE + UDC_IR);

    uint16_t eir = io_read16(UDC_BASE + UDC_EIR);
    uint16_t ssr = io_read16(UDC_BASE + UDC_SSR);
    io_write16(UDC_BASE + UDC_SSR, ssr);
    uint16_t tr = io_read16(UDC_BASE + UDC_TR);
    io_write16(UDC_BASE + UDC_TR, tr);

    if (ssr &
            ( UDC_SSR_BAERR     // byte align error
            | UDC_SSR_TMERR     // timeout error
            | UDC_SSR_BSERR     // bit stuff error
            | UDC_SSR_TCERR     // token crc error
            | UDC_SSR_DCERR     // data crc error
            | UDC_SSR_EOERR     // EB Overrun error
            | UDC_SSR_VBUSOFF   // VBUS Off
            | UDC_SSR_VBUSON    // VBUS On
            | UDC_SSR_TBM       // toggle bit mismatch
            | UDC_SSR_SDE       // speed detect end
            | UDC_SSR_HFRM      // host forced resume
            | UDC_SSR_HFSUSP    // host forced suspend
            | UDC_SSR_HFRES)) { // host forced reset
        sys_irq_handler(ssr);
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

    case EVENT_COMPLETE:
        if (event->complete.xfer->complete) {
            event->complete.xfer->complete(gadget, event->complete.xfer);
        }
        break;
    }
}


/******************************************************************************/
/* UDC API */

void udc_enable(udc_gadget_t *new_gadget)
{
    event_queue = xQueueCreate(16, sizeof(event_t));

    // enable clock
    io_write32(UDC_BASE + UDC_CLKGEN, UDC_CLKGEN_CLKDIV(0) |
            UDC_CLKGEN_CLKSRCSEL_EXT);
    io_write32(UDC_BASE + UDC_CLKENB, UDC_CLKENB_PCLKMODE |
            UDC_CLKENB_CLKGENENB | UDC_CLKENB_ALWAYS);

    udc_bind(NULL);

    // Enable Device interrupts
    io_setbits16(UDC_BASE + UDC_SCR, UDC_SCR_HRESE      // reset int
                                   | UDC_SCR_HSUSPE     // suspend int
                                   | UDC_SCR_RRDE       // reverse read data
                                   | UDC_SCR_SPDEN      // speed detect int
                                   | UDC_SCR_VBUSONEN   // vbus rising int
                                   | UDC_SCR_VBUSOFFEN);// vbus falling int

    // enable external VBUS detection
    io_setbits16(UDC_BASE + UDC_USERTEST, UDC_USERTEST_VBUSENB);

    // Clear ep0 interrupt and enable the ep0 interrupt
    io_write16(UDC_BASE + UDC_EIR, BIT(0));
    io_setbits16(UDC_BASE + UDC_EIER, BIT(0));

    irq_register(IRQN_UDC, irq_handler, NULL);
    irq_enable(IRQN_UDC);

    udc_bind(new_gadget);
}

void udc_reset(void)
{
    io_setbits16(UDC_BASE + UDC_PCR, UDC_PCR_PCE);
    mdelay(25);
    io_clrbits16(UDC_BASE + UDC_PCR, UDC_PCR_PCE);
}

void udc_task(TickType_t ticks)
{
    event_t event;

    if (xQueueReceive(event_queue, &event, ticks)) {
        recv_event(&event);
        while (xQueueReceive(event_queue, &event, 0)) {
            recv_event(&event);
        }
    }
}

void udc_bind(struct udc_gadget *new_gadget)
{
    event_t event = {
        .type = EVENT_RESET,
        .reset.speed = UDC_SPEED_NONE,
    };
    xQueueSend(event_queue, &event, portMAX_DELAY);

    // turn off phy, and make sure the host sees it with a short delay
    io_clrbits16(UDC_BASE + UDC_USERTEST, UDC_USERTEST_VBUSENB);
    io_setbits16(UDC_BASE + UDC_PCR, UDC_PCR_PCE);
    mdelay(25);

    memset(&udc, 0, sizeof(udc));
    gadget = new_gadget;

    if (gadget) {
        // turn on the PHY
        io_clrbits16(UDC_BASE + UDC_PCR, UDC_PCR_PCE);
        io_setbits16(UDC_BASE + UDC_USERTEST, UDC_USERTEST_VBUSENB);
    }
}

bool udc_get_vbus(void)
{
    return vbus;
}

uint16_t udc_get_status(void)
{
    return udc.status;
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

void udc_ep0_xfer(void *buf, size_t length)
{
    memset(&udc.ep0_xfer, 0, sizeof(udc.ep0_xfer));
    udc.ep0_xfer.buf = (void *) buf;
    udc.ep0_xfer.length = length;
    udc_ep_enqueue(udc.ep[0].address, &udc.ep0_xfer);
}

void udc_ep_stall(int ep, bool stall)
{
    int ep_idx = USB_EP_GET_IDX(ep);
    if (ep_idx >= EP_COUNT) {
        return;
    }

    IRQN_CRITICAL_BEGIN(IRQN_UDC);

    if (ep_idx == 0) {
        if (stall) {
            io_setbits16(UDC_BASE + UDC_EP0CR, UDC_EP0CR_ESS);
            io_setbits16(UDC_BASE + UDC_EIER, BIT(ep_idx));
        }
    } else {
        io_write16(UDC_BASE + UDC_IR, ep_idx);
        if (stall) {
            io_setbits16(UDC_BASE + UDC_ECR, UDC_ECR_ESS);
        } else {
            io_clrsetbits16(UDC_BASE + UDC_ECR, UDC_ECR_ESS, UDC_ECR_FLUSH);
            io_write16(UDC_BASE + UDC_ESR, UDC_ESR_FSC | UDC_ESR_FFS);
            io_write16(UDC_BASE + UDC_EIR, BIT(ep_idx));
        }
    }

    IRQN_CRITICAL_END(IRQN_UDC);
}

void udc_ep_halt(int ep, bool halt)
{
    int ep_idx = USB_EP_GET_IDX(ep);
    if (ep_idx < 1 || ep_idx >= EP_COUNT) {
        return;
    }

    IRQN_CRITICAL_BEGIN(IRQN_UDC);

    udc.ep[ep_idx].halted = halt;

    io_write16(UDC_BASE + UDC_IR, ep_idx);
    size_t len = io_read16(UDC_BASE + UDC_BRCR) * sizeof(uint16_t);

    if (USB_EP_DIR_IS_IN(ep) && (udc.ep[ep_idx].queue != NULL || len > 0)) {
        return;
    }

    udc_ep_stall(ep, halt);

    IRQN_CRITICAL_END(IRQN_UDC);
}

bool udc_ep_is_halted(int ep)
{
    int ep_idx = USB_EP_GET_IDX(ep);
    if (ep_idx < 1 || ep_idx >= EP_COUNT) {
        return false;
    }

    return udc.ep[ep_idx].halted;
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
    udc.ep[ep_idx].address = ep;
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

    udc_ep_stall(ep, false);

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

    return desc->bEndpointAddress;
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
    udc_ep_nuke(ep, -ESHUTDOWN);
    io_clrbits16(UDC_BASE + UDC_EIER, BIT(ep_idx));
    io_clrbits16(UDC_BASE + UDC_ERR, BIT(ep_idx));
    io_setbits16(UDC_BASE + UDC_ERR, BIT(ep_idx));

    IRQN_CRITICAL_END(IRQN_UDC);
}

void udc_ep_enqueue(int ep, udc_xfer_t *xfer)
{
    int ep_idx = USB_EP_GET_IDX(ep);
    if (ep_idx >= EP_COUNT) {
        return;
    }

    xfer->actual = 0;
    xfer->address = ep;
    xfer->status = -EINPROGRESS;
    xfer->next = NULL;

    IRQN_CRITICAL_BEGIN(IRQN_UDC);

    udc_xfer_t **list = &udc.ep[ep_idx].queue;
    bool launch = (*list == NULL);
    while (*list) {
        list = &((*list)->next);
    }
    *list = xfer;

    if (launch) {
        if (ep_idx == 0) {
            io_write16(UDC_BASE + UDC_EP0SR, UDC_EP0SR_RSR);
            if (udc.ep0_state == EP0_STATE_IN && ep_in(0)) {
                udc.ep0_state = EP0_STATE_STATUS_IN;
            }
        } else {
            io_write16(UDC_BASE + UDC_IR, BIT(ep_idx));
            if (USB_EP_DIR_IS_IN(ep)) {
                ep_in(ep_idx);
            }
        }
    }

    IRQN_CRITICAL_END(IRQN_UDC);

    io_setbits16(UDC_BASE + UDC_EIER, BIT(ep_idx));
}

void udc_ep_nuke(int ep, int status)
{
    int ep_idx = USB_EP_GET_IDX(ep);
    if (ep_idx >= EP_COUNT) {
        return;
    }
    udc_xfer_t *xfer;

    IRQN_CRITICAL_BEGIN(IRQN_UDC);

    while ((xfer = udc.ep[ep_idx].queue) != NULL) {
        xfer->status = status;
        udc.ep[ep_idx].queue = xfer->next;
        if (xfer->complete) {
            xfer->complete(gadget, xfer);
        }
    }

    IRQN_CRITICAL_END(IRQN_UDC);
}
