/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdint.h>

#include "arm.h"
#include "driver/clock.h"
#include "io.h"
#include "mach/clkpwr.h"


#define OSCIN_CLK 27000000UL

void clock_init(void)
{
    // Set PLL0 to 5268.75 MHz
    io_clrsetbits32(CLKPWR_BASE + CLKPWR_PLL0, 0x00FFFFFF, CLKPWR_PLL(12, 470, 1));

    // Set PLL1 to 148.50 MHz
    io_clrsetbits32(CLKPWR_BASE + CLKPWR_PLL1, 0x00FFFFFF, CLKPWR_PLL(13, 143, 1));

    // ~533 MHz CPU, ~133 MHz AHB, ~66 MHz APB
    io_clrsetbits32(CLKPWR_BASE + CLKPWR_CLKMODE, 0x43F003FF, 0x003000C0);

    // ITCM must be enabled to apply changes
    const uint32_t sctlr = get_sctlr();
    set_sctlr(sctlr | SCTLR_I);

    io_setbits32(CLKPWR_BASE + CLKPWR_PWRMODE, CLKPWR_PWRMODE_CHGPLL);
    while (io_read32(CLKPWR_BASE + CLKPWR_PWRMODE) & CLKPWR_PWRMODE_CHGPLL)
        ;

    set_sctlr(sctlr);
}

uint32_t clock_get_pll(const int num)
{
    uint32_t pll = 0;

    if (num == 0) {
        pll = io_read32(CLKPWR_BASE + CLKPWR_PLL0);
    } else if (num == 1) {
        pll = io_read32(CLKPWR_BASE + CLKPWR_PLL1);
    }

    const uint32_t pdiv = (pll >> 18) & 0x3F;
    const uint32_t mdiv = (pll >> 8) & 0x3FF;
    const uint32_t sdiv = (pll >> 0) & 0xFF;

    return (mdiv * (OSCIN_CLK / 10)) / (pdiv * (1 << sdiv)) * 10;
}
