/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <errno.h>
#include <stdalign.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arm/cache.h"
#include "driver/nand.h"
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

#define MACH_LF1000 0x7EC

enum {
    USB_VREQ_DATA,
    USB_VREQ_CMD,
    USB_VREQ_GET,
    USB_VREQ_SET,
};

enum {
    USB_VREQ_DATA_MEM_WRITE,
    USB_VREQ_DATA_MEM_READ,
};

enum {
    USB_VREQ_CMD_RUN,
    USB_VREQ_CMD_NAND_RESCAN,
    USB_VREQ_CMD_NAND_RAW_PAGE_WRITE,
    USB_VREQ_CMD_NAND_RAW_PAGE_READ,
    USB_VREQ_CMD_NAND_ERASE_BLOCK,
    USB_VREQ_CMD_NAND_MARK_OKAY,
    USB_VREQ_CMD_NAND_HWECC_SECTOR_WRITE,
    USB_VREQ_CMD_NAND_HWECC_SECTOR_READ,
};

enum {
    USB_VREQ_GETSET_CMDLINE,
    USB_VREQ_GET_NAND_STATUS,
    USB_VREQ_GET_NAND_ID,
    USB_VREQ_GET_NAND_INFO,
};

typedef struct data_mem_info data_mem_info_t;
struct data_mem_info {
    uintptr_t base;
    size_t length;
};

typedef struct cmd_nand_info cmd_nand_info_t;
struct cmd_nand_info {
    int chip_num;
    uintptr_t base;
    int row;
    int col;
    int length;
    int count;
};

typedef struct cmd_nand_hwecc_info cmd_nand_hwecc_info_t;
struct cmd_nand_hwecc_info {
    int chip_num;
    uintptr_t base;
    int sector;
    int count;
};

struct usb_config_descriptor {
    struct usb_cfg_descriptor cfg;
    struct usb_if_descriptor if0;
    struct usb_ep_descriptor if0_ep[2];
} __packed;

static int configuration;
static udc_xfer_t xfer_ep0;
static udc_xfer_t xfer_out;
static udc_xfer_t xfer_in;
static char *cmdline;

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

static void set_cmdline_complete(udc_gadget_t *gadget, const udc_xfer_t *xfer)
{
    (void) gadget;

    if (xfer->status != 0) {
        return;
    }

    if (xfer->actual > 0 && cmdline[0] == 0) {
        free(cmdline);
        cmdline = NULL;
        return;
    }

    cmdline[xfer->actual] = 0;
}

static void data_complete(udc_gadget_t *gadget, const udc_xfer_t *xfer)
{
    (void) gadget;

    uint16_t wValue = (uintptr_t) xfer->user;

    if (xfer->status != 0) {
        return;
    }

    switch (wValue) {
    case USB_VREQ_DATA_MEM_WRITE:
        {
            data_mem_info_t *info = xfer->buf;
            udc_ep_nuke(USB_BULK_EP_OUT, -ECONNRESET);
            memset(&xfer_out, 0, sizeof(xfer_out));
            xfer_out.buf = (void *) info->base;
            xfer_out.length = info->length;
            udc_ep_enqueue(USB_BULK_EP_OUT, &xfer_out);
        }
        break;

    case USB_VREQ_DATA_MEM_READ:
        {
            data_mem_info_t *info = xfer->buf;
            udc_ep_nuke(USB_BULK_EP_IN, -ECONNRESET);
            memset(&xfer_in, 0, sizeof(xfer_in));
            xfer_in.buf = (void *) info->base;
            xfer_in.length = info->length;
            udc_ep_enqueue(USB_BULK_EP_IN, &xfer_in);
        }
        break;

    default:
        break;
    }
}

static void cmd_complete(udc_gadget_t *gadget, const udc_xfer_t *xfer)
{
    (void) gadget;

    uint16_t wValue = (uintptr_t) xfer->user;

    if (xfer->status != 0) {
        return;
    }

    switch (wValue) {
    case USB_VREQ_CMD_RUN:
        {
            uintptr_t address = *(uintptr_t *) xfer->buf;
            disable_irqs();
            mmu_disable();
            void (*entrypoint)(uint32_t r0, uint32_t mach_id, void *atags) = (void *) address;
            entrypoint(0, MACH_LF1000, build_atags(cmdline));
        }
        break;

    case USB_VREQ_CMD_NAND_RAW_PAGE_WRITE:
        {
            cmd_nand_info_t *info = xfer->buf;
            if (info->chip_num != 0 && info->chip_num != 1) {
                return;
            }
            if (nand_acquire(info->chip_num, KTICK_MAX)) {
                for (int i = 0; i < info->count; i++) {
                    void *buf = (void *) info->base + i * info->length;
                    if (!nand_write_page_raw(info->row + i, info->col, buf, info->length)) {
                        break;
                    }
                }
                nand_release();
            }
        }
        break;

    case USB_VREQ_CMD_NAND_RAW_PAGE_READ:
        {
            cmd_nand_info_t *info = xfer->buf;
            if (info->chip_num != 0 && info->chip_num != 1) {
                return;
            }
            if (nand_acquire(info->chip_num, KTICK_MAX)) {
                for (int i = 0; i < info->count; i++) {
                    void *buf = (void *) info->base + i * info->length;
                    nand_read_page_raw(info->row + i, info->col, buf, info->length);
                }
                nand_release();
            }
        }
        break;

    case USB_VREQ_CMD_NAND_ERASE_BLOCK:
        {
            cmd_nand_info_t *info = xfer->buf;
            if (info->chip_num != 0 && info->chip_num != 1) {
                return;
            }
            if (nand_acquire(info->chip_num, KTICK_MAX)) {
                nand_erase_block(info->row);
                nand_release();
            }
        }
        break;

    case USB_VREQ_CMD_NAND_MARK_OKAY:
        {
            cmd_nand_info_t *info = xfer->buf;
            if (info->chip_num != 0 && info->chip_num != 1) {
                return;
            }
            int block_size = (int) nand_chip[info->chip_num].info->block_size;
            int blocks = (int) (nand_chip[info->chip_num].info->size / block_size);
            int page_size = nand_chip[info->chip_num].info->page_size;
            int pages_per_block = block_size / page_size;
            int block = info->row / pages_per_block;
            if (block >= 0 && block < blocks) {
                nand_chip[info->chip_num].bad_blocks[block / 8] &= ~BIT(block % 8);
            }
        }
        break;

    case USB_VREQ_CMD_NAND_HWECC_SECTOR_WRITE:
        {
            cmd_nand_hwecc_info_t *info = xfer->buf;
            if (info->chip_num != 0 && info->chip_num != 1) {
                return;
            }
            if (nand_acquire(info->chip_num, KTICK_MAX)) {
                for (int i = 0; i < info->count; i++) {
                    void *buf = (void *) info->base + i * NAND_SECTOR_SIZE;
                    if (!nand_write_sector(info->sector + i, buf)) {
                        break;
                    }
                }
                nand_release();
            }
        }
        break;

    case USB_VREQ_CMD_NAND_HWECC_SECTOR_READ:
        {
            cmd_nand_hwecc_info_t *info = xfer->buf;
            if (info->chip_num != 0 && info->chip_num != 1) {
                return;
            }
            if (nand_acquire(info->chip_num, KTICK_MAX)) {
                for (int i = 0; i < info->count; i++) {
                    void *buf = (void *) info->base + i * NAND_SECTOR_SIZE;
                    if (nand_read_sector(info->sector + i, buf) < 0) {
                        break;
                    }
                }
                nand_release();
            }
        }
        break;

    default:
        break;
    }
}

static bool gadget_vendor_handler(const struct usb_setup_packet *setup)
{
    static union {
        uintptr_t address;
        int16_t nand_status;
        data_mem_info_t data_mem_info;
        cmd_nand_info_t cmd_nand_page_info;
        cmd_nand_hwecc_info_t cmd_nand_hwecc_info;
    } u;

    if (setup->RequestType.recipient != USB_REQTYPE_RECIPIENT_DEVICE) {
        return false;
    }

    switch (setup->bRequest) {
    case USB_VREQ_DATA:
        if (!usb_reqtype_is_to_device(setup)) {
            return false;
        }
        switch (setup->wValue) {
        case USB_VREQ_DATA_MEM_WRITE:
        case USB_VREQ_DATA_MEM_READ:
            if (setup->wLength != sizeof(u.data_mem_info)) {
                return false;
            }
            memset(&xfer_ep0, 0, sizeof(xfer_ep0));
            xfer_ep0.buf = &u.data_mem_info;
            xfer_ep0.length = sizeof(u.data_mem_info);
            xfer_ep0.user = (void *)(uintptr_t) setup->wValue;
            xfer_ep0.complete = data_complete;
            udc_ep_enqueue(0, &xfer_ep0);
            return true;

        default:
            break;
        }
        break;

    case USB_VREQ_CMD:
        if (!usb_reqtype_is_to_device(setup)) {
            return false;
        }
        switch (setup->wValue) {
        case USB_VREQ_CMD_RUN:
            if (setup->wLength != sizeof(u.address)) {
                return false;
            }
            memset(&xfer_ep0, 0, sizeof(xfer_ep0));
            xfer_ep0.buf = &u.address;
            xfer_ep0.length = sizeof(u.address);
            xfer_ep0.user = (void *)(uintptr_t) setup->wValue;
            xfer_ep0.complete = cmd_complete;
            udc_ep_enqueue(0, &xfer_ep0);
            return true;

        case USB_VREQ_CMD_NAND_RESCAN:
            {
                if (setup->wLength != 0) {
                    return false;
                }
                int chip_num = setup->wIndex;
                if (chip_num == 0 || chip_num == 1) {
                    nand_scan(chip_num);
                }
            }
            return true;

        case USB_VREQ_CMD_NAND_RAW_PAGE_WRITE:
        case USB_VREQ_CMD_NAND_RAW_PAGE_READ:
        case USB_VREQ_CMD_NAND_ERASE_BLOCK:
        case USB_VREQ_CMD_NAND_MARK_OKAY:
            if (setup->wLength != sizeof(u.cmd_nand_page_info)) {
                return false;
            }
            memset(&xfer_ep0, 0, sizeof(xfer_ep0));
            xfer_ep0.buf = &u.cmd_nand_page_info;
            xfer_ep0.length = sizeof(u.cmd_nand_page_info);
            xfer_ep0.user = (void *)(uintptr_t) setup->wValue;
            xfer_ep0.complete = cmd_complete;
            udc_ep_enqueue(0, &xfer_ep0);
            return true;

        case USB_VREQ_CMD_NAND_HWECC_SECTOR_WRITE:
        case USB_VREQ_CMD_NAND_HWECC_SECTOR_READ:
            if (setup->wLength != sizeof(u.cmd_nand_hwecc_info)) {
                return false;
            }
            memset(&xfer_ep0, 0, sizeof(xfer_ep0));
            xfer_ep0.buf = &u.cmd_nand_hwecc_info;
            xfer_ep0.length = sizeof(u.cmd_nand_hwecc_info);
            xfer_ep0.user = (void *)(uintptr_t) setup->wValue;
            xfer_ep0.complete = cmd_complete;
            udc_ep_enqueue(0, &xfer_ep0);
            return true;

        default:
            break;
        }
        break;

    case USB_VREQ_GET:
        if (!usb_reqtype_is_to_host(setup)) {
            return false;
        }

        switch (setup->wValue) {
        case USB_VREQ_GETSET_CMDLINE:
            udc_ep0_xfer(cmdline, cmdline ? MIN(setup->wLength, strlen(cmdline)) : 0);
            return true;

        case USB_VREQ_GET_NAND_STATUS:
            {
                u.nand_status = -1;
                if (nand_acquire(setup->wIndex, KTICK_MAX)) {
                    u.nand_status = nand_status();
                    nand_release();
                }
                udc_ep0_xfer(&u.nand_status, MIN(setup->wLength, sizeof(u.nand_status)));
                nand_release();
                return true;
            }
            break;

        case USB_VREQ_GET_NAND_ID:
            {
                int chip_num = setup->wIndex;
                if (chip_num == 0 || chip_num == 1) {
                    uint64_t nand_id = nand_chip[chip_num].chip_id;
                    udc_ep0_xfer(&nand_id, MIN(setup->wLength, sizeof(nand_id)));
                    return true;
                }
            }
            break;

        case USB_VREQ_GET_NAND_INFO:
            {
                int chip_num = setup->wIndex;
                if (chip_num == 0 || chip_num == 1) {
                    const nand_info_t *info = nand_chip[chip_num].info;
                    udc_ep0_xfer((void *) info, MIN(setup->wLength, sizeof(*info)));
                    return true;
                }
            }
            break;

        default:
            break;
        }
        break;

    case USB_VREQ_SET:
        if (!usb_reqtype_is_to_device(setup)) {
            return false;
        }

        switch (setup->wValue) {
        case USB_VREQ_GETSET_CMDLINE:
            free(cmdline);
            cmdline = malloc(setup->wLength + 1);
            if (cmdline == NULL) {
                return false;
            }

            memset(&xfer_ep0, 0, sizeof(xfer_ep0));
            xfer_ep0.buf = cmdline;
            xfer_ep0.length = setup->wLength;
            xfer_ep0.complete = set_cmdline_complete;
            udc_ep_enqueue(0, &xfer_ep0);
            return true;

        default:
            break;
        }
        break;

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
        .irq_set_speed = irq_set_speed,
    },
    .desc.str = str_desc,
    .desc.nstr = COUNTOF(str_desc),
};
