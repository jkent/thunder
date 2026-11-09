/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "../udc/udc.h"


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
    THUNDER_STATUS_ERROR_NAND = -6,
    THUNDER_STATUS_ERROR_OOM,
    THUNDER_STATUS_ERROR_ILLMEM,
    THUNDER_STATUS_ERROR_PARAM,
    THUNDER_STATUS_ERROR_MALFORMED,
    THUNDER_STATUS_ERROR_UNDEF,
    THUNDER_STATUS_OK,
};

extern udc_gadget_t thunder_gadget;

bool thunder_req_setup(uint16_t index, const void *req_buf, size_t req_len, void **data_buf, size_t data_len);
void thunder_req_handler(uint16_t index, const void *req_buf, size_t req_len, const void *data_buf, size_t data_len);
void thunder_send_rsp(int16_t status, const void *rsp_buf, size_t rsp_len, const void *data_buf, size_t data_len);
void thunder_send_err(int16_t status, const char *msg);

