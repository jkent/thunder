/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>


typedef struct display display_t;
struct display {
    uint16_t width;
    uint16_t height;
    uint16_t hbp;
    uint16_t hfp;
    uint16_t vbp;
    uint16_t vfp;
};

const display_t *display_init(void);
void display_backlight_enable(bool enable);
