/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stddef.h>

#include "gfx/dp.h"


#define COLOR_BLACK         0
#define COLOR_BLUE          1
#define COLOR_GREEN         2
#define COLOR_CYAN          3
#define COLOR_RED           4
#define COLOR_MAGENTA       5
#define COLOR_BROWN         6
#define COLOR_LTGREY        7
#define COLOR_DKGREY        8
#define COLOR_LTBLUE        9
#define COLOR_LTGREEN       10
#define COLOR_LTCYAN        11
#define COLOR_LTRED         12
#define COLOR_LTMAGENTA     13
#define COLOR_YELLOW        14
#define COLOR_WHITE         15

typedef struct fb fb_t;
struct fb {
    const dp_t *dp;
    uint8_t *mem;
    int width;
    int height;
    int bpp;
};

extern fb_t *fb_init(const dp_t *dp);
void fb_load_screen(fb_t *fb, const uint8_t *data, size_t len);
