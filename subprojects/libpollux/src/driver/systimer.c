/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <stdint.h>

#include "driver/clock.h"
#include "driver/systimer.h"
#include "lib/io.h"
#include "mach/timer.h"


#define SYSTIMER_BASE TIMER0_BASE

void systimer_init(const int hz)
{
    /* Setup TCLK for 1MHz */
    io_write32(SYSTIMER_BASE + TIMER_CLKGEN,
            TIMER_CLKGEN_CLKDIV((clock_get_pll(1) / 1000000) - 1) |
            TIMER_CLKGEN_CLKSRCSEL(1));
    io_write32(SYSTIMER_BASE + TIMER_CLKENB, TIMER_CLKENB_CLKGENENB);

    io_clrsetbits32(SYSTIMER_BASE + TIMER_CONTROL, 0x7F,
            TIMER_CONTROL_INTPEND | TIMER_CONTROL_INTENB | TIMER_CONTROL_SELTCLK(3));
    io_write32(SYSTIMER_BASE + TIMER_COUNT, 0);
    io_write32(SYSTIMER_BASE + TIMER_MATCH, 1000000 / hz - 1);
    io_setbits32(SYSTIMER_BASE + TIMER_CONTROL, TIMER_CONTROL_RUN);
}

void systimer_clear(void)
{
    io_setbits32(SYSTIMER_BASE + TIMER_CONTROL, TIMER_CONTROL_INTPEND);
}
