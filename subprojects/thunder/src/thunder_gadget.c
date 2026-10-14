/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "stdlib.h"
#include "arm/cache.h"
#include "driver/udc.h"
#include "lib/atags.h"
#include "lib/usb_ch9.h"


#define USB_VID 0x0403
#define USB_PID 0x7BAD
#define DEV_VER 0x0100

#define USB_BULK_EP_OUT (1 | USB_EP_DIR_OUT)
#define USB_BULK_EP_IN  (2 | USB_EP_DIR_IN)

#define MANUFACTURER_STRING u"Jeff Kent <jeff@jkent.net>"
#define PRODUCT_STRING u"LF1000 Device"
#define SERIALNUM_STRING u"0123456789"
#define INTERFACE_STRING u"Thunder Bootloader"

enum {
    USB_VREQ_ENQUEUE_OUT,
    USB_VREQ_ENQUEUE_IN,
    USB_VREQ_SET_CMDLINE,
    USB_VREQ_EXECUTE,
};

typedef struct xfer_info xfer_info_t;
struct xfer_info {
    uintptr_t base;
    size_t length;
};

struct usb_config_descriptor {
    struct usb_cfg_descriptor cfg;
    struct usb_if_descriptor if0;
    struct usb_ep_descriptor if0_ep[2];
} __packed;

static int configuration;
static udc_xfer_t xfer_out;
static udc_xfer_t xfer_in;
static char *cmdline;

__aligned(2)
static struct usb_device_descriptor hs_dev_desc = {
    .bLength            = sizeof(struct usb_device_descriptor),
    .bDescriptorType    = USB_DESC_DEVICE,
    .bcdUSB             = USB_SRN_2_0,
    .bMaxPacketSize0    = 64,
    .idVendor           = USB_VID,
    .idProduct          = USB_PID,
    .bcdDevice          = DEV_VER,
    .iManufacturer      = 1,
    .iProduct           = 2,
    .iSerialNumber      = 3,
    .bNumConfigurations = 1,
};

__aligned(2)
static struct usb_device_qualifier_descriptor hs_dq_desc = {
    .bLength            = sizeof(struct usb_device_qualifier_descriptor),
    .bDescriptorType    = USB_DESC_DEVICE_QUALIFIER,
    .bcdUSB             = USB_SRN_2_0,
    .bMaxPacketSize0    = 64,
    .bNumConfigurations = 1,
};

__aligned(2)
static struct usb_config_descriptor hs_cfg_desc = {
    .cfg = {
        .bLength                = sizeof(struct usb_cfg_descriptor),
        .bDescriptorType        = USB_DESC_CONFIGURATION,
        .wTotalLength           = sizeof(struct usb_config_descriptor),
        .bNumInterfaces         = 1,
        .bConfigurationValue    = 1,
        .bmAttributes           = USB_SCD_SELF_POWERED,
    },
    .if0 = {
        .bLength                = sizeof(struct usb_if_descriptor),
        .bDescriptorType        = USB_DESC_INTERFACE,
        .bInterfaceNumber       = 0,
        .bAlternateSetting      = 0,
        .bNumEndpoints          = 2,
        .iInterface             = 4,
    },
    .if0_ep[0] = {
        .bLength                = sizeof(struct usb_ep_descriptor),
        .bDescriptorType        = USB_DESC_ENDPOINT,
        .bEndpointAddress       = USB_BULK_EP_OUT,
        .bmAttributes           = USB_EP_TYPE_BULK,
        .wMaxPacketSize         = 512,
    },
    .if0_ep[1] = {
        .bLength                = sizeof(struct usb_ep_descriptor),
        .bDescriptorType        = USB_DESC_ENDPOINT,
        .bEndpointAddress       = USB_BULK_EP_IN,
        .bmAttributes           = USB_EP_TYPE_BULK,
        .wMaxPacketSize         = 512,
    },
};

__aligned(2)
static struct usb_device_descriptor fs_dev_desc = {
    .bLength            = sizeof(struct usb_device_descriptor),
    .bDescriptorType    = USB_DESC_DEVICE,
    .bcdUSB             = USB_SRN_2_0,
    .bMaxPacketSize0    = 64,
    .idVendor           = USB_VID,
    .idProduct          = USB_PID,
    .bcdDevice          = DEV_VER,
    .iManufacturer      = 1,
    .iProduct           = 2,
    .iSerialNumber      = 3,
    .bNumConfigurations = 1,
};

__aligned(2)
static struct usb_device_qualifier_descriptor fs_dq_desc = {
    .bLength            = sizeof(struct usb_device_qualifier_descriptor),
    .bDescriptorType    = USB_DESC_DEVICE_QUALIFIER,
    .bcdUSB             = USB_SRN_2_0,
    .bMaxPacketSize0    = 64,
    .bNumConfigurations = 1,
};

__aligned(2)
static struct usb_config_descriptor fs_cfg_desc = {
    .cfg = {
        .bLength                = sizeof(struct usb_cfg_descriptor),
        .bDescriptorType        = USB_DESC_CONFIGURATION,
        .wTotalLength           = sizeof(struct usb_config_descriptor),
        .bNumInterfaces         = 1,
        .bConfigurationValue    = 1,
        .bmAttributes           = USB_SCD_SELF_POWERED,
    },
    .if0 = {
        .bLength                = sizeof(struct usb_if_descriptor),
        .bDescriptorType        = USB_DESC_INTERFACE,
        .bInterfaceNumber       = 0,
        .bAlternateSetting      = 0,
        .bNumEndpoints          = 2,
        .iInterface             = 4,
    },
    .if0_ep[0] = {
        .bLength                = sizeof(struct usb_ep_descriptor),
        .bDescriptorType        = USB_DESC_ENDPOINT,
        .bEndpointAddress       = USB_BULK_EP_OUT,
        .bmAttributes           = USB_EP_TYPE_BULK,
        .wMaxPacketSize         = 64,
    },
    .if0_ep[1] = {
        .bLength                = sizeof(struct usb_ep_descriptor),
        .bDescriptorType        = USB_DESC_ENDPOINT,
        .bEndpointAddress       = USB_BULK_EP_IN,
        .bmAttributes           = USB_EP_TYPE_BULK,
        .wMaxPacketSize         = 64,
    },
};

__aligned(2)
static struct usb_string_descriptor str0_desc = {
    .bLength = sizeof(struct usb_string_descriptor) + 2,
    .bDescriptorType = USB_DESC_STRING,
    .wString = { 0x0409 },
};

__aligned(2)
static struct usb_string_descriptor str1_desc = {
    .bLength = sizeof(struct usb_string_descriptor) +
            sizeof(MANUFACTURER_STRING),
    .bDescriptorType = USB_DESC_STRING,
    .wString = MANUFACTURER_STRING,
};

__aligned(2)
static struct usb_string_descriptor str2_desc = {
    .bLength = sizeof(struct usb_string_descriptor) + sizeof(PRODUCT_STRING),
    .bDescriptorType = USB_DESC_STRING,
    .wString = PRODUCT_STRING,
};

__aligned(2)
static struct usb_string_descriptor str3_desc = {
    .bLength = sizeof(struct usb_string_descriptor) + sizeof(SERIALNUM_STRING),
    .bDescriptorType = USB_DESC_STRING,
    .wString = SERIALNUM_STRING,
};

__aligned(2)
static struct usb_string_descriptor str4_desc = {
    .bLength = sizeof(struct usb_string_descriptor) + sizeof(INTERFACE_STRING),
    .bDescriptorType = USB_DESC_STRING,
    .wString = INTERFACE_STRING,
};

static struct usb_string_descriptor *str_desc[] = {
    &str0_desc,
    &str1_desc,
    &str2_desc,
    &str3_desc,
    &str4_desc,
};

static bool gadget_vendor_handler(const struct usb_setup_packet *setup)
{
    static xfer_info_t xfer_info;
    static uintptr_t address;

    switch (setup->bRequest) {
    case USB_VREQ_ENQUEUE_OUT:
    case USB_VREQ_ENQUEUE_IN:
        if (setup->RequestType.recipient != USB_REQTYPE_RECIPIENT_DEVICE) {
            return false;
        }
        if (!usb_reqtype_is_to_device(setup)) {
            return false;
        }
        if (setup->wLength != sizeof(xfer_info)) {
            return false;
        }
        udc_ep0_xfer(&xfer_info, sizeof(xfer_info), (void *)(uintptr_t) setup->bRequest);
        return true;

    case USB_VREQ_SET_CMDLINE:
        if (setup->RequestType.recipient != USB_REQTYPE_RECIPIENT_DEVICE) {
            return false;
        }
        if (!usb_reqtype_is_to_device(setup)) {
            return false;
        }
        char *new_cmdline = realloc(cmdline, setup->wLength + 1);
        if (!new_cmdline) {
            free(cmdline);
            return false;
        }
        cmdline = new_cmdline;
        udc_ep0_xfer(&cmdline, setup->wLength, (void *)(uintptr_t) setup->bRequest);
        return true;

    case USB_VREQ_EXECUTE:
        if (setup->RequestType.recipient != USB_REQTYPE_RECIPIENT_DEVICE) {
            return false;
        }
        if (!usb_reqtype_is_to_device(setup)) {
            return false;
        }
        if (setup->wLength != sizeof(address)) {
            return false;
        }
        udc_ep0_xfer(&address, sizeof(address), (void *)(uintptr_t) setup->bRequest);
        return true;

    default:
        break;
    }

    return false;
}

static int on_reset(udc_gadget_t *gadget)
{
    (void) gadget;

    udc_ep_disable(0x81);
    udc_ep_disable(0x02);
    configuration = 0;

    return 0;
}

static int on_setup(udc_gadget_t *gadget, const struct usb_setup_packet *setup)
{
    (void) gadget;

    if (setup->RequestType.type == USB_REQTYPE_TYPE_VENDOR) {
        if (gadget_vendor_handler(setup)) {
            return 1;
        }
    }

    return 0;
}

static int on_set_config(udc_gadget_t *gadget, int value)
{
    if (value == configuration) {
        return configuration;
    }
    configuration = value;

    if (configuration == 0) {
        udc_ep_disable(USB_BULK_EP_OUT);
        udc_ep_disable(USB_BULK_EP_IN);
        return configuration;
    }

    if (configuration == 1) {
        struct usb_config_descriptor *desc = (struct usb_config_descriptor *) gadget->desc.cfg;
        udc_ep_enable(&desc->if0_ep[0]);
        udc_ep_enable(&desc->if0_ep[1]);
        return configuration;
    }

    return -1;
}

static int on_complete(udc_gadget_t *gadget, const udc_xfer_t *xfer)
{
    (void) gadget;

    if (xfer->address == 0) {
        switch ((uintptr_t) xfer->user) {
        case USB_VREQ_ENQUEUE_OUT:
            {
                xfer_info_t *xfer_info = xfer->buf;
                udc_ep_nuke(USB_BULK_EP_OUT, ECONNRESET);
                memset(&xfer_out, 0, sizeof(xfer_out));
                xfer_out.buf = (void *) xfer_info->base;
                xfer_out.length = xfer_info->length;
                udc_ep_enqueue(USB_BULK_EP_OUT, &xfer_out);
            }
            break;

        case USB_VREQ_ENQUEUE_IN:
            {
                xfer_info_t *xfer_info = xfer->buf;
                udc_ep_nuke(USB_BULK_EP_IN, ECONNRESET);
                memset(&xfer_in, 0, sizeof(xfer_in));
                xfer_in.buf = (void *) xfer_info->base;
                xfer_in.length = xfer_info->length;
                udc_ep_enqueue(USB_BULK_EP_IN, &xfer_in);
            }
            break;

        case USB_VREQ_SET_CMDLINE:
            cmdline[xfer->actual] = '\0';
            break;

        case USB_VREQ_EXECUTE:
            {
                disable_irqs();
                mmu_disable();
                void (*entrypoint)(uint32_t r0, uint32_t mach_id, void *atags) = (void *)*(uintptr_t *) xfer->buf;
                entrypoint(0, 0x7ec, build_atags(cmdline));
            }

        default:
            break;
        }
    }

    return 0;
}

static int irq_set_speed(udc_gadget_t *gadget, enum udc_speed speed)
{
    switch (speed) {
    case UDC_SPEED_FULL:
        gadget->desc.dev = &fs_dev_desc;
        gadget->desc.other = &hs_dev_desc;
        gadget->desc.dq = &fs_dq_desc;
        gadget->desc.cfg = &fs_cfg_desc.cfg;
        break;

    case UDC_SPEED_HIGH:
        gadget->desc.dev = &hs_dev_desc;
        gadget->desc.other = &fs_dev_desc;
        gadget->desc.dq = &hs_dq_desc;
        gadget->desc.cfg = &hs_cfg_desc.cfg;
        break;

    default:
        break;
    }

    return 0;
}

udc_gadget_t thunder_gadget = {
    .event = {
        .reset = on_reset,
        .setup = on_setup,
        .set_config = on_set_config,
        .complete = on_complete,
        .irq_set_speed = irq_set_speed,
    },
    .desc.str = str_desc,
    .desc.nstr = COUNTOF(str_desc),
};
