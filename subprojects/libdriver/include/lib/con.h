/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "driver/fb.h"


typedef struct con con_t;
struct con {
    framebuffer_t *fb;
    uint16_t *mem;
    int rows;
    int cols;
    int row;
    int col;
    uint8_t attr;

    void (*update_hook)(void *user);
    void *user;
};

con_t *con_init(framebuffer_t *fb);
void con_clear(con_t *con);
void con_setpos(con_t *con, int col, int row);
void con_setattr(con_t *con, int fg, int bg);
void con_putch(con_t *con, char c);
void con_print(con_t *con, const char *s);
void con_field(con_t *con, const char *s, int col);
void con_write(con_t *con, const char *s, int len);
