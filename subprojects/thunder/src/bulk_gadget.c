/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>

#include "lib/usb_ch9.h"
#include "driver/udc.h"


#define USB_VID 0x04e8
#define USB_PID 0x1234

#define USB_BULK_EP_OUT (1 | USB_EP_DIR_OUT)
#define USB_BULK_EP_IN  (2 | USB_EP_DIR_IN)

struct usb_config_descriptor {
    struct usb_cfg_descriptor cfg;
    struct usb_if_descriptor if0;
    struct usb_ep_descriptor if0_ep[2];
} __packed;

__aligned(2)
static struct usb_device_descriptor hs_dev_desc = {
    .bLength            = sizeof(struct usb_device_descriptor),
    .bDescriptorType    = USB_DESC_DEVICE,
    .bcdUSB             = USB_SRN_2_0,
    .bMaxPacketSize0    = 64,
    .idVendor           = USB_VID,
    .idProduct          = USB_PID,
    .iManufacturer      = 1,
    .iProduct           = 2,
    .bNumConfigurations = 1,
};

__aligned(2)
static struct usb_device_qualifier_descriptor hs_dq_desc = {
    .bLength            = sizeof(struct usb_device_qualifier_descriptor),
    .bDescriptorType    = USB_DESC_DEVICE_QUALIFIER,
    .bcdUSB             = USB_SRN_2_0,
    .bMaxPacketSize0    = 8,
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
    .bMaxPacketSize0    = 8,
    .idVendor           = USB_VID,
    .idProduct          = USB_PID,
    .iManufacturer      = 1,
    .iProduct           = 2,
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

#define MANUFACTURER_STRING u"Jeff Kent <jeff@jkent.net>"
#define PRODUCT_STRING u"LF1000 Device"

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

static struct usb_string_descriptor *str_desc[] = {
    &str0_desc,
    &str1_desc,
    &str2_desc,
};

static int configuration = 0;

__aligned(2)
static uint8_t buffer[1024];

static udc_xfer_t xfer_out;
static udc_xfer_t xfer_in;

static bool gadget_vendor_handler(const struct usb_setup_packet *setup)
{
    switch (setup->bRequest) {
    case 0x00:
        if (setup->RequestType.recipient != USB_REQTYPE_RECIPIENT_DEVICE) {
            return false;
        }

        if (setup->wLength == 0 || setup->wLength > sizeof(buffer)) {
            return false;
        }

        udc_ep0_xfer(buffer, MIN(setup->wLength, sizeof(buffer)));
        return true;

    default:
        break;
    }

    return false;
}

static int on_vbus(udc_gadget_t *gadget, bool state)
{
    (void) gadget;

    if (state) {
        puts("VBUS on");
    } else {
        puts("VBUS off");
    }

    return 0;
}

static int on_reset(udc_gadget_t *gadget)
{
    (void) gadget;

    puts("RESET");

    udc_ep_disable(0x81);
    udc_ep_disable(0x02);
    configuration = 0;

    return 0;
}

static int on_suspend(udc_gadget_t *gadget, bool state)
{
    (void) gadget;

    if (state) {
        puts("SUSPEND");
    } else {
        puts("RESUME");
    }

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

        xfer_out.length = sizeof(buffer);
        xfer_out.buf = buffer;
        xfer_in.buf = buffer;
        udc_ep_enqueue(0x01, &xfer_out);
        return configuration;
    }

    return -1;
}

static int on_complete(udc_gadget_t *gadget, const udc_xfer_t *xfer)
{
    (void) gadget;

    if (xfer->address == USB_BULK_EP_OUT) {
        udc_ep_enqueue(USB_BULK_EP_OUT, &xfer_out);
        if (xfer->actual != 0) {
            xfer_in.length = xfer->actual;
            udc_ep_enqueue(USB_BULK_EP_IN, &xfer_in);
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

udc_gadget_t bulk_gadget = {
    .event = {
        .vbus = on_vbus,
        .reset = on_reset,
        .suspend = on_suspend,
        .setup = on_setup,
        .set_config = on_set_config,
        .complete = on_complete,

        .irq_set_speed = irq_set_speed,
    },
    .desc.str = str_desc,
    .desc.nstr = COUNTOF(str_desc),
};
