/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

/* This is a driver for 720p VGA */

#include "driver/dp.h"
#include "mach/dpc.h"


const dp_t dp_nc600 = {
    .width = 1280,
    .height = 720,
    .clkgen0 = DPC_CLKGEN0_CLKDIV0(4) | DPC_CLKGEN0_CLKSRCSEL_PLL0,
    .clkgen1 = DPC_CLKGEN1_CLKDIV1(0) | DPC_CLKGEN1_CLKSRCSEL_CLKGEN0,
    .hbp = 170,
    .hfp = 110,
    .hsw = 5,
    .vbp = 70,
    .vfp = 5,
    .vsw = 5,
    .bpp = 8,
};
