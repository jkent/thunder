/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>


typedef struct fb fb_t;
typedef struct dp dp_t;
struct dp {
    void (*init)(fb_t *fb);
    void (*backlight)(bool enable);
    uint32_t clkgen0;
    uint32_t clkgen1;
    uint32_t ctrl0;
    uint16_t width;
    uint16_t height;
    uint16_t hbp;
    uint16_t hfp;
    uint16_t hsw;
    uint16_t vbp;
    uint16_t vfp;
    uint16_t vsw;
    uint8_t bpp;
};

extern const dp_t dp_primary;
extern const dp_t dp_secondary;
