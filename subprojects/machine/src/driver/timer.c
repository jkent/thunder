/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <stdint.h>

#include "driver/clock.h"
#include "driver/timer.h"
#include "io.h"
#include "mach/timer.h"


void timer_init(void)
{
    /* Setup TCLK for 1MHz */
    io_write32(TIMER4_BASE + TIMER_CLKGEN,
            TIMER_CLKGEN_CLKDIV((clock_get_pll(1) / 1000000) - 1) |
            TIMER_CLKGEN_CLKSRCSEL(1));
    io_write32(TIMER4_BASE + TIMER_CLKENB, TIMER_CLKENB_CLKGENENB);

    io_clrsetbits32(TIMER4_BASE + TIMER_CONTROL, 0x7F, TIMER_CONTROL_SELTCLK(3));
    io_write32(TIMER4_BASE + TIMER_COUNT, 0);
    io_write32(TIMER4_BASE + TIMER_MATCH, 0xFFFFFFFF);
    io_setbits32(TIMER4_BASE + TIMER_CONTROL, TIMER_CONTROL_RUN);
}

void timer_deinit(void)
{
    io_write32(TIMER4_BASE + TIMER_CONTROL, 0);
    io_write32(TIMER4_BASE + TIMER_CLKENB, 0);
    io_write32(TIMER4_BASE + TIMER_CLKGEN, 0);
}

uint32_t timer_get_us(void)
{
    io_setbits32(TIMER4_BASE + TIMER_CONTROL, TIMER_CONTROL_LDCNT);
    io_clrbits32(TIMER4_BASE + TIMER_CONTROL, TIMER_CONTROL_LDCNT);
    return io_read32(TIMER4_BASE + TIMER_COUNT);
}

void udelay(const uint32_t us)
{
    uint32_t expiry = timer_get_us() + us;
    while ((int32_t)(expiry - timer_get_us()) >= 0)
        ;
}

void mdelay(const uint32_t ms)
{
    udelay(1000 * ms);
}
