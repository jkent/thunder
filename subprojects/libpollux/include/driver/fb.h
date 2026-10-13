/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "lib/display.h"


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

typedef struct framebuffer framebuffer_t;
struct framebuffer {
    const display_t *display;
    uint8_t *mem;
    int width;
    int height;
};

framebuffer_t *framebuffer_init(const display_t *display);
