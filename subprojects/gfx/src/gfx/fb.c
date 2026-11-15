/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <malloc.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "gfx/dp.h"
#include "gfx/fb.h"
#include "io.h"
#include "mach/alive.h"
#include "mach/dpc.h"
#include "mach/gpio.h"
#include "mach/mlc.h"


const uint16_t palette[16] = {
    0x0000,   /* Black */
    0x0015,   /* Blue */
    0x0540,   /* Green */
    0x0555,   /* Cyan */
    0xA800,   /* Red */
    0xA815,   /* Magenta */
    0xAAA0,   /* Brown */
    0xAD55,   /* Light Grey */
    0x52AA,   /* Dark Grey */
    0x52BF,   /* Light Blue */
    0x57EA,   /* Light Green */
    0x57FF,   /* Light Cyan */
    0xFAAA,   /* Light Red */
    0xFABF,   /* Light Magenta */
    0xFFEA,   /* Yellow */
    0xFFFF,   /* Bright White */
};

static void dpc_init(fb_t *fb)
{
    /* Configure PVD pins for DPC */
    io_clrsetbits32(GPIOA_BASE + GPIO_ALTFNL, 0x0000FFFF, 0x00005555);
    io_clrsetbits32(GPIOB_BASE + GPIO_ALTFNH, 0xFFFFFFFF, 0x55555555);
    io_setbits32(GPIOA_BASE + GPIO_OUTENB, 0x000000FF);
    io_setbits32(GPIOB_BASE + GPIO_OUTENB, 0xFFFF0000);

    /* Configure clocking, 6 MHz */
    io_clrbits32(DPC0_BASE + DPC_CLKENB, DPC_CLKENB_PCLKMODE);
    io_clrsetbits32(DPC0_BASE + DPC_CLKGEN0, DPC_CLKGEN0_OUTCLKENB | DPC_CLKGEN0_OUTCLKDELAY0_MASK |
            DPC_CLKGEN0_CLKDIV0_MASK | DPC_CLKGEN0_CLKSRCSEL_MASK, fb->dp->clkgen0 | DPC_CLKGEN0_OUTCLKINV0);
    io_clrsetbits32(DPC0_BASE + DPC_CLKGEN1, DPC_CLKGEN1_OUTCLKDELAY1_MASK | DPC_CLKGEN1_CLKDIV1_MASK |
            DPC_CLKGEN1_CLKSRCSEL_MASK, fb->dp->clkgen1 | DPC_CLKGEN1_OUTCLKINV1);
    io_setbits32(DPC0_BASE + DPC_CLKENB, DPC_CLKENB_CLKGENENB);

    /* Configure control registers */
    io_clrsetbits16(DPC0_BASE + DPC_CTRL0, DPC_CTRL0_SCANMODE | DPC_CTRL0_SEAVENB | DPC_CTRL0_DELAYRGB_MASK |
            DPC_CTRL0_POLFIELD | DPC_CTRL0_POLVSYNC | DPC_CTRL0_POLHSYNC, DPC_CTRL0_RGBMODE | DPC_CTRL0_INTPEND);
    io_clrsetbits16(DPC0_BASE + DPC_CTRL1, DPC_CTRL1_SWAPRB | DPC_CTRL1_YCRANAGE | DPC_CTRL1_FORMAT_MASK |
            DPC_CTRL1_YCORDER_CRYCBY | DPC_CTRL1_BDITHER_MASK | DPC_CTRL1_GDITHER_MASK | DPC_CTRL1_RDITHER_MASK,
            DPC_CTRL1_FORMAT_RGB888);
    io_setbits16(DPC0_BASE + DPC_CTRL2, DPC_CTRL2_PADCLK_INV | DPC_CTRL2_PADCLK_VCLK2);

    /* Configure horizontal */
    io_write16(DPC0_BASE + DPC_HSWIDTH, fb->dp->hsw - 1);
    io_write16(DPC0_BASE + DPC_HASTART, fb->dp->hsw + fb->dp->hbp - 1);
    io_write16(DPC0_BASE + DPC_HAEND, fb->dp->hsw + fb->dp->hbp + fb->dp->width - 1);
    io_write16(DPC0_BASE + DPC_HTOTAL, fb->dp->hsw + fb->dp->hbp + fb->dp->width + fb->dp->hfp - 1);

    /* Configure vertical */
    io_write16(DPC0_BASE + DPC_VSWIDTH, fb->dp->vsw - 1);
    io_write16(DPC0_BASE + DPC_VASTART, fb->dp->vsw + fb->dp->vbp - 1);
    io_write16(DPC0_BASE + DPC_VAEND, fb->dp->vsw + fb->dp->vbp + fb->dp->height - 1);
    io_write16(DPC0_BASE + DPC_VTOTAL, fb->dp->vsw + fb->dp->vbp + fb->dp->height + fb->dp->vfp - 1);

    /* Configure delays */
    io_write16(DPC0_BASE + DPC_UDELAY0, DPC_UDELAY0_DELAYDE(7) | DPC_UDELAY0_DELAYVS(7) |
            DPC_UDELAY0_DELAYHS(7));

    /* Configure vsync offset */
    io_write16(DPC0_BASE + DPC_VSEOFFSET, 1);
    io_write16(DPC0_BASE + DPC_VSSOFFSET, 1);
    io_write16(DPC0_BASE + DPC_EVSSOFFSET, 1);
    io_write16(DPC0_BASE + DPC_EVSEOFFSET, 1);

    io_setbits16(DPC0_BASE + DPC_CTRL0, DPC_CTRL0_ENB);
}

static void mlc_init(fb_t *fb)
{
    /* Configure clock */
    io_clrsetbits32(MLC0_BASE + MLC_CLKENB, MLC_CLKENB_PCLKMODE | MLC_CLKENB_BCLKMODE_MASK,
            MLC_CLKENB_BCLKMODE_DYNAMIC);

    /* Configure screen size */
    io_write32(MLC0_BASE + MLC_SCREENSIZE, MLC_SCREENSIZE_HEIGHT(fb->dp->height - 1) |
            MLC_SCREENSIZE_WIDTH(fb->dp->width - 1));

    /* Configure layer priority and disable interlacing */
    io_clrbits32(MLC0_BASE + MLC_CONTROLT, MLC_CONTROLT_PRIORITY_MASK | MLC_CONTROLT_FIELDENB);

    /* Set background color to black */
    io_write32(MLC0_BASE + MLC_BGCOLOR, 0x000000);

    /* Configure layer 0 */
    io_write32(MLC0_BASE + MLC_ADDRESS0, (uintptr_t) fb->mem);
    io_clrsetbits32(MLC0_BASE + MLC_CONTROL0, MLC_CONTROL0_LOCKSIZE_MASK, MLC_CONTROL0_LOCKSIZE_8);
    io_write32(MLC0_BASE + MLC_HSTRIDE0, fb->dp->bpp / 8);
    io_write32(MLC0_BASE + MLC_VSTRIDE0, fb->width * DIV_ROUND_UP(fb->dp->bpp, 8));
    io_write32(MLC0_BASE + MLC_LEFTRIGHT0, MLC_LEFTRIGHT0_LEFT(0) |
            MLC_LEFTRIGHT0_RIGHT(fb->width - 1));
    io_write32(MLC0_BASE + MLC_TOPBOTTOM0, MLC_TOPBOTTOM0_TOP(0) |
            MLC_TOPBOTTOM0_BOTTOM(fb->height - 1));
    io_clrsetbits32(MLC0_BASE + MLC_CONTROL0, MLC_CONTROL0_FORMAT_MASK, MLC_CONTROL0_FORMAT_PTR5G6B5);
    io_setbits32(MLC0_BASE + MLC_CONTROL0, MLC_CONTROL0_DIRTYFLAG);

    /* Turn on layer 0 */
    io_setbits32(MLC0_BASE + MLC_CONTROL0, MLC_CONTROL0_PALETTEPWD);
    io_setbits32(MLC0_BASE + MLC_CONTROL0, MLC_CONTROL0_PALETTESLD);
    io_setbits32(MLC0_BASE + MLC_CONTROL0, MLC_CONTROL0_LAYERENB);
    io_setbits32(MLC0_BASE + MLC_CONTROL0, MLC_CONTROL0_DIRTYFLAG);

    /* Load palette */
    for (int i = 0; i < COUNTOF(palette); i++) {
        io_write32(MLC0_BASE + MLC_PALETTE0, MLC_PALETTE0_PALETTEADDR(i) |
                MLC_PALETTE0_PALLETEDATA(palette[i]));
    }
    io_setbits32(MLC0_BASE + MLC_CONTROL0, MLC_CONTROL0_DIRTYFLAG);

    /* Turn on MLC */
    io_setbits32(MLC0_BASE + MLC_CONTROLT, MLC_CONTROLT_PIXELBUFFER_PWD);
    io_setbits32(MLC0_BASE + MLC_CONTROLT, MLC_CONTROLT_PIXELBUFFER_SLD);
    io_setbits32(MLC0_BASE + MLC_CONTROLT, MLC_CONTROLT_MLCENB);
    io_setbits32(MLC0_BASE + MLC_CONTROLT, MLC_CONTROLT_DIRTYFLAG);
}

fb_t *fb_init(const dp_t *dp)
{
    static fb_t fb;

    if (dp->init) {
        dp->init(&fb);
    }

    fb.dp = dp;
    fb.width = dp->width;
    fb.height = dp->height;
    fb.bpp = dp->bpp;

    fb.mem = memalign(32, fb.width * fb.height * (fb.bpp / 8));
    if (fb.mem == NULL) {
        return NULL;
    }
    memset(fb.mem, 0xF, fb.width * fb.height * (fb.bpp / 8));

    dpc_init(&fb);
    mlc_init(&fb);
    if (dp->backlight) {
        dp->backlight(true);
    }

    return &fb;
}

void fb_load_screen(fb_t *fb, const uint8_t *data, size_t len)
{
    size_t bytes = fb->width * fb->height / 4;
    uint8_t *bitmap = malloc(bytes);
    int i = 0, j = 0;

    while (i < len) {
        uint8_t op = data[i++];
        if (op & 0x80) {
            op &= 0x7F;
            do {
                bitmap[j++] = data[i];
            } while (op--);
            i++;
        } else {
            do {
                bitmap[j++] = data[i++];
            } while (op--);
        }
    }

    for (i = 0, j = 0; i < bytes; i++) {
        const uint8_t colors[] = {COLOR_BLACK, COLOR_DKGREY, COLOR_LTGREY, COLOR_WHITE};
        fb->mem[j++] = colors[(bitmap[i] >> 6) & 3];
        fb->mem[j++] = colors[(bitmap[i] >> 4) & 3];
        fb->mem[j++] = colors[(bitmap[i] >> 2) & 3];
        fb->mem[j++] = colors[(bitmap[i] >> 0) & 3];
    }

    free(bitmap);
}
