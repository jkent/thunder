/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

/* This is a driver for 720p VGA */

#include "gfx/dp.h"
#include "mach/dpc.h"


const dp_t dp_primary = {
    .width = 1280,
    .height = 720,
    .clkgen0 = DPC_CLKGEN0_CLKDIV0(1) | DPC_CLKGEN0_CLKSRCSEL_PLL1,
    .clkgen1 = DPC_CLKGEN1_CLKDIV1(0) | DPC_CLKGEN1_CLKSRCSEL_CLKGEN0,
    .ctrl0 = DPC_CTRL0_RGBMODE | DPC_CTRL0_INTPEND | DPC_CTRL0_POLVSYNC | DPC_CTRL0_POLHSYNC,
    .hbp = 220,
    .hfp = 110,
    .hsw = 40,
    .vbp = 20,
    .vfp = 5,
    .vsw = 5,
    .bpp = 8,
};
