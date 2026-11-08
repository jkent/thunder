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

#include "debug.h"
#include "driver/udc.h"
#include "lib/usb_ch9.h"
#include "thunder.h"
#include "thunder_descriptors.h"


struct req_hdr {
    uint16_t header_len;
    uint16_t index;
    size_t payload_len;
    alignas(4) char payload[];
};

struct rsp_hdr {
    uint16_t header_len;
    int16_t status;
    size_t payload_len;
    alignas(4) char payload[];
};

static int configuration;
static void *req_buffer;

static void in_complete(udc_gadget_t *gadget, udc_xfer_t *xfer)
{
    (void) gadget;

    if (xfer->buf) {
        free(xfer->buf);
        xfer->buf = NULL;
    }
    free(xfer);
}

static void handle_req(void *buf, size_t len)
{
    struct req_hdr *req = buf;

    if (len < sizeof(*req) || req->header_len != sizeof(*req) || len < req->header_len + req->payload_len) {
        thunder_send_err(THUNDER_STATUS_ERROR_MALFORMED, "malformed request");
        return;
    }

    thunder_req_handler(req->index, req->payload, req->payload_len);
}

static void out_complete(udc_gadget_t *gadget, udc_xfer_t *xfer)
{
    (void) gadget;

    if (xfer->status == 0) {
        handle_req(xfer->buf, xfer->actual);
    }

    if (xfer->status >= 0) {
        udc_ep_enqueue(USB_BULK_EP_OUT, xfer);
    }
}

static int reset(udc_gadget_t *gadget)
{
    (void) gadget;

    if (configuration == 1) {
        udc_ep_disable(USB_BULK_EP_OUT);
        udc_ep_disable(USB_BULK_EP_IN);
        free(req_buffer);
        req_buffer = NULL;
        configuration = 0;
    }

    return 0;
}

static int set_config(udc_gadget_t *gadget, udc_speed_t speed, int value)
{
    (void) gadget;

    struct usb_config_descriptor *desc;

    if (configuration != value && value == 1) {
        if (speed == UDC_SPEED_HIGH) {
            desc = &hs_cfg_desc;
        } else {
            desc = &fs_cfg_desc;
        }

        udc_ep_enable(&desc->if0_ep[0]);
        udc_ep_enable(&desc->if0_ep[1]);

        req_buffer = malloc(SZ_4K + SZ_1M);
        if (req_buffer == NULL) {
            return 0;
        }

        /* start an OUT transfer */
        udc_xfer_t *out_xfer = malloc(sizeof(udc_xfer_t));
        if (out_xfer == NULL) {
            return 0;
        }
        out_xfer->length = SZ_4K + SZ_1M;
        out_xfer->buf = req_buffer;
        out_xfer->complete = out_complete;
        udc_ep_enqueue(USB_BULK_EP_OUT, out_xfer);

        configuration = value;
    }

    return value;
}

udc_gadget_t thunder_gadget = {
    .event = {
        .reset = reset,
        .set_config = set_config,
    },
    .desc.fs_dev_desc = &fs_dev_desc,
    .desc.fs_dq_desc = &fs_dq_desc,
    .desc.fs_cfg_desc = &fs_cfg_desc.cfg,
    .desc.hs_dev_desc = &hs_dev_desc,
    .desc.hs_dq_desc = &hs_dq_desc,
    .desc.hs_cfg_desc = &hs_cfg_desc.cfg,
    .desc.str_desc_list = str_desc_list,
    .desc.str_desc_count = COUNTOF(str_desc_list),
};

void thunder_send_rsp(int16_t status, const void *data, size_t data_len)
{
    size_t rsp_len = sizeof(struct rsp_hdr) + ((data_len + 1) & ~1);
    struct rsp_hdr *rsp = malloc(rsp_len);
    if (rsp == NULL) {
        return;
    }
    rsp->status = status;
    rsp->header_len = sizeof(*rsp);
    rsp->payload_len = data_len;
    memcpy(rsp->payload, data, data_len);

    udc_xfer_t *in_xfer = malloc(sizeof(udc_xfer_t) + data_len);
    if (!in_xfer) {
        free(rsp);
        return;
    }
    in_xfer->buf = rsp;
    in_xfer->length = rsp_len;
    in_xfer->complete = in_complete;
    udc_ep_enqueue(USB_BULK_EP_IN, in_xfer);
}

void thunder_send_err(int16_t status, const char *msg)
{
    thunder_send_rsp(status, msg, strlen(msg));
}
