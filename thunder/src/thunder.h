/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stddef.h>

#include "driver/udc.h"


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

void thunder_req_handler(uint16_t index, const void *data, size_t len);
void thunder_send_rsp(int16_t status, const void *data, size_t data_len);
void thunder_send_err(int16_t status, const char *msg);

