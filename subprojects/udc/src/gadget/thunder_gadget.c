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

#include "lib/debug.h"
#include "gadget/thunder.h"
#include "gadget/thunder_descriptors.h"
#include "udc/udc.h"
#include "udc/usb_ch9.h"


struct req_hdr {
    uint16_t index;
    uint16_t req_len;
    size_t data_len;
    alignas(4) char req[];
};

struct rsp_hdr {
    int16_t status;
    uint16_t rsp_len;
    size_t data_len;
    alignas(4) char rsp[];
};

static int configuration;
static void *req_buf, *rsp_buf, *req_data;
static udc_xfer_t req_xfer;
static udc_xfer_t rsp_xfer, rsp_data_xfer;

static void req_complete(udc_gadget_t *gadget, udc_xfer_t *xfer);

static void req_data_complete(udc_gadget_t *gadget, udc_xfer_t *xfer)
{
    (void) gadget;

    struct req_hdr *req = xfer->user;

    if (xfer->status >= 0) {
        if (xfer->actual >= req->data_len) {
            thunder_req_handler(req->index, req->req, req->req_len, xfer->buf, req->data_len);
        }

        req_xfer.length = 512;
        req_xfer.buf = req_buf;
        req_xfer.complete = req_complete;
        req_xfer.zero = true;
        udc_ep_queue(USB_BULK_EP_OUT, &req_xfer);
    }
}

static void req_complete(udc_gadget_t *gadget, udc_xfer_t *xfer)
{
    (void) gadget;

    struct req_hdr *req = xfer->buf;
    bool error = false;

    if (xfer->status >= 0) {
        req_data = NULL;
        if (xfer->actual < sizeof(*req) || xfer->actual - sizeof(*req) != req->req_len) {
            thunder_send_err(THUNDER_STATUS_ERROR_MALFORMED, "malformed request");
            error = true;
        }

        if (!error) {
            error = thunder_req_setup(req->index, req->req, req->req_len, &req_data, req->data_len);
        }

        if (!error) {
            if (req->data_len > 0) {
                req_xfer.buf = req_data;
                req_xfer.length = req->data_len;
                req_xfer.complete = req_data_complete;
                req_xfer.user = req;
                req_xfer.zero = true;
                udc_ep_queue(USB_BULK_EP_OUT, &req_xfer);
            } else {
                thunder_req_handler(req->index, req->req, req->req_len, NULL, 0);
                req_xfer.length = 512;
                req_xfer.buf = req_buf;
                req_xfer.complete = req_complete;
                req_xfer.zero = true;
                udc_ep_queue(USB_BULK_EP_OUT, &req_xfer);
            }
        }

        if (error) {
            udc_ep_set_halt(USB_BULK_EP_OUT, true);
        }
    }
}

static int reset(udc_gadget_t *gadget)
{
    (void) gadget;

    if (configuration == 1) {
        udc_ep_disable(USB_BULK_EP_OUT);
        udc_ep_disable(USB_BULK_EP_IN);
        free(req_buf);
        req_buf = NULL;
        free(rsp_buf);
        rsp_buf = NULL;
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

        req_buf = malloc(512);
        if (req_buf == NULL) {
            return 0;
        }

        rsp_buf = malloc(512);
        if (rsp_buf == NULL) {
            return 0;
        }

        /* start a req OUT transfer */
        req_xfer.length = 512;
        req_xfer.buf = req_buf;
        req_xfer.complete = req_complete;
        req_xfer.zero = true;
        udc_ep_queue(USB_BULK_EP_OUT, &req_xfer);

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

void thunder_send_rsp(int16_t status, const void *buf, size_t buf_len, const void *data_buf, size_t data_len)
{
    struct rsp_hdr *rsp = rsp_buf;

    if (sizeof(*rsp) + buf_len > 512) {
        return;
    }
    rsp->status = status;
    rsp->rsp_len = buf_len;
    rsp->data_len = data_len;
    if (buf_len) {
        memcpy(rsp->rsp, buf, buf_len);
    }

    rsp_xfer.buf = rsp;
    rsp_xfer.length = (sizeof(*rsp) + buf_len + 1) & ~1;
    udc_ep_queue(USB_BULK_EP_IN, &rsp_xfer);

    if (data_len != 0) {
        rsp_data_xfer.buf = (void *) data_buf;
        rsp_data_xfer.length = (data_len + 1) & ~1;
        udc_ep_queue(USB_BULK_EP_IN, &rsp_data_xfer);
    }
}

void thunder_send_err(int16_t status, const char *msg)
{
    thunder_send_rsp(status, msg, strlen(msg), NULL, 0);
}
