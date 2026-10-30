/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdalign.h>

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

struct usb_config_descriptor {
    struct usb_cfg_descriptor cfg;
    struct usb_if_descriptor if0;
    struct usb_ep_descriptor if0_ep[2];
} __packed;

alignas(2)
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

alignas(2)
static struct usb_device_qualifier_descriptor hs_dq_desc = {
    .bLength            = sizeof(struct usb_device_qualifier_descriptor),
    .bDescriptorType    = USB_DESC_DEVICE_QUALIFIER,
    .bcdUSB             = USB_SRN_2_0,
    .bMaxPacketSize0    = 64,
    .bNumConfigurations = 1,
};

alignas(2)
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

alignas(2)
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

alignas(2)
static struct usb_device_qualifier_descriptor fs_dq_desc = {
    .bLength            = sizeof(struct usb_device_qualifier_descriptor),
    .bDescriptorType    = USB_DESC_DEVICE_QUALIFIER,
    .bcdUSB             = USB_SRN_2_0,
    .bMaxPacketSize0    = 64,
    .bNumConfigurations = 1,
};

alignas(2)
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

alignas(2)
static struct usb_string_descriptor str0_desc = {
    .bLength = sizeof(struct usb_string_descriptor) + 2,
    .bDescriptorType = USB_DESC_STRING,
    .wString = { 0x0409 },
};

alignas(2)
static struct usb_string_descriptor str1_desc = {
    .bLength = sizeof(struct usb_string_descriptor) +
            sizeof(MANUFACTURER_STRING),
    .bDescriptorType = USB_DESC_STRING,
    .wString = MANUFACTURER_STRING,
};

alignas(2)
static struct usb_string_descriptor str2_desc = {
    .bLength = sizeof(struct usb_string_descriptor) + sizeof(PRODUCT_STRING),
    .bDescriptorType = USB_DESC_STRING,
    .wString = PRODUCT_STRING,
};

alignas(2)
static struct usb_string_descriptor str3_desc = {
    .bLength = sizeof(struct usb_string_descriptor) + sizeof(SERIALNUM_STRING),
    .bDescriptorType = USB_DESC_STRING,
    .wString = SERIALNUM_STRING,
};

alignas(2)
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
