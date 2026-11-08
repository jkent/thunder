/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "FreeRTOS.h"
#include "queue.h"

#include "lib/usb_ch9.h"


typedef enum udc_speed udc_speed_t;
enum udc_speed {
    UDC_SPEED_NONE,
    UDC_SPEED_FULL,
    UDC_SPEED_HIGH,
};

typedef struct udc_gadget udc_gadget_t;
typedef struct udc_gadget_events udc_gadget_events_t;
typedef struct udc_gadget_descriptors udc_gadget_descriptors_t;
typedef struct udc_xfer udc_xfer_t;

struct udc_gadget_events {
    int (*vbus)(udc_gadget_t *gadget, bool state);
    int (*reset)(udc_gadget_t *gadget);
    int (*suspend)(udc_gadget_t *gadget, bool state);
    int (*setup)(udc_gadget_t *gadget, const struct usb_setup_packet *setup);
    int (*set_config)(udc_gadget_t *gadget, udc_speed_t speed, int value);
};

struct udc_gadget_descriptors {
    struct usb_device_descriptor *fs_dev_desc;
    struct usb_device_qualifier_descriptor *fs_dq_desc;
    struct usb_cfg_descriptor *fs_cfg_desc;
    struct usb_device_descriptor *hs_dev_desc;
    struct usb_device_qualifier_descriptor *hs_dq_desc;
    struct usb_cfg_descriptor *hs_cfg_desc;
    struct usb_string_descriptor **str_desc_list;
    int str_desc_count;
};

struct udc_gadget {
    struct udc_gadget_events event;
    struct udc_gadget_descriptors desc;
    void *user;
};

struct udc_xfer {
    void *buf;
    size_t length;
    size_t actual;
    void *user;
    int address;
    int status;
    udc_xfer_t *next;
    void (*complete)(udc_gadget_t *gadget, udc_xfer_t *xfer);
    bool zero;
};

/* udc operations */
void udc_enable(udc_gadget_t *new_gadget);
void udc_reset(void);
void udc_task(TickType_t ticks);
void udc_bind(udc_gadget_t *new_gadget);
bool udc_get_vbus(void);
uint16_t udc_get_status(void);
void udc_set_self_powered(bool self_powered);
void udc_set_remote_wakeup(bool remote_wakeup);

/* ep operations */
void udc_ep0_xfer(void *buf, size_t length);
void udc_ep_stall(int ep, bool stall);
void udc_ep_halt(int ep, bool halt);
bool udc_ep_is_halted(int ep);
int udc_ep_enable(const struct usb_ep_descriptor *desc);
void udc_ep_disable(int ep);
void udc_ep_enqueue(int ep, udc_xfer_t *xfer);
void udc_ep_nuke(int ep, int status);
