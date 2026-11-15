/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "gfx/fb.h"
#include "gfx/con.h"
#include "gfx/font.h"
#include "irq.h"
#include "io.h"
#include "mach/dpc.h"
#include "macros.h"


#define font font_8x16

static void con_update(void *arg)
{
    con_t *con = arg;

    io_setbits16(DPC0_BASE + DPC_CTRL0, DPC_CTRL0_INTPEND);

    if (con->update_hook) {
        con->update_hook(con->user);
    }

    for (int row = 0; row < con->rows; row++) {
        int y = row * font.height;
        for (int col = 0; col < con->cols; col++) {
            int x = col * font.width;
            uint16_t cell = con->mem[row * con->cols + col];
            uint8_t c = cell & 0xFF;
            uint8_t fg = (cell >> 8) & 0xF;
            uint8_t bg = (cell >> 12) & 0xF;
            const uint8_t *glyph = &font.data[(c - font.first) * font.height];
            for (int cell_y = 0; cell_y < font.height; cell_y++) {
                const uint8_t *glyph_row = glyph + cell_y;
                for (int cell_x = 0; cell_x < font.width; cell_x++) {
                    uint8_t *pixel = &con->fb->mem[(y + cell_y) * con->fb->width + x + cell_x];
                    if (c >= font.first && c <= font.last && *glyph_row & BIT(font.width - 1 - cell_x)) {
                        *pixel = fg;
                    } else {
                        *pixel = bg;
                    }
                }
            }
        }
    }
}

con_t *con_init(fb_t *fb)
{
    static con_t con;

    con.fb = fb;
    con.cols = fb->dp->width / font.width;
    con.rows = fb->dp->height / font.height;
    con.mem = calloc(con.rows * con.cols, 2);
    if (con.mem == NULL) {
        return NULL;
    }

    con_setattr(&con, COLOR_WHITE, COLOR_BLACK);
    con_setpos(&con, 0, 0);
    con_clear(&con);

    io_setbits16(DPC0_BASE + DPC_CTRL0, DPC_CTRL0_INTENB);
    irq_register(IRQN_PDISPLAY, con_update, &con);
    irq_enable(IRQN_PDISPLAY);

    return &con;
}

void con_clear(con_t *con)
{
    for (int i = 0; i < con->cols * con->rows; i++) {
        con->mem[i] = 0x0000;
    }
}

void con_setpos(con_t *con, int col, int row)
{
    con->col = col;
    con->row = row;
}

void con_setattr(con_t *con, int fg, int bg)
{
    fg &= 15;
    bg &= 15;
    con->attr = bg << 4 | fg;
}

void con_putch(con_t *con, char c)
{
    bool handled = false;

    if (c == '\n') {
        con->col = con->cols;
        handled = true;
    }

    if (con->col >= con->cols) {
        con->col = 0;
        if (++con->row >= con->rows) {
            con->row--;
            memcpy(con->mem, con->mem + con->cols, (con->rows - 1) * con->cols * 2);
        }
    }

    if (!handled) {
        con->mem[con->row * con->cols + con->col++] = con->attr << 8 | c;
    }
}

void con_print(con_t *con, const char *s)
{
    while (*s) {
        con_putch(con, *s++);
    }
}

void con_field(con_t *con, const char *s, int col)
{
    while (con->col < col && *s) {
        con_putch(con, *s++);
    }
    while (con->col < col) {
        con_putch(con, ' ');
    }
}

void con_write(con_t *con, const char *s, int len)
{
    while (len--) {
        con_putch(con, *s++);
    }
}
