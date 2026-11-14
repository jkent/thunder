/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "io.h"
#include "irq.h"
#include "driver/clock.h"
#include "driver/systick.h"
#include "mach/timer.h"


void systick_init(int hz)
{
    /* Setup TCLK for 1MHz */
    io_write32(SYSTICK_BASE + TIMER_CLKENB, TIMER_CLKENB_CLKGENENB);
    io_write32(SYSTICK_BASE + TIMER_CLKGEN, TIMER_CLKGEN_CLKDIV(191) | TIMER_CLKGEN_CLKSRCSEL(0));
    io_write32(SYSTICK_BASE + TIMER_CONTROL, TIMER_CONTROL_INTPEND | TIMER_CONTROL_INTENB);
    io_write32(SYSTICK_BASE + TIMER_COUNT, 0);
    io_write32(SYSTICK_BASE + TIMER_MATCH, 1000000 / hz - 1);
    io_setbits32(SYSTICK_BASE + TIMER_CONTROL, TIMER_CONTROL_RUN);
}

void systick_deinit(void)
{
    io_write32(SYSTICK_BASE + TIMER_CONTROL, 0);
    io_write32(SYSTICK_BASE + TIMER_CLKENB, 0);
    io_write32(SYSTICK_BASE + TIMER_CLKGEN, 0);
}

void systick_register_irq(void)
{
    irq_register(IRQN_SYSTICK, systick_handler, NULL);
    irq_enable(IRQN_SYSTICK);
}

void systick_clear(void)
{
    io_setbits32(SYSTICK_BASE + TIMER_CONTROL, TIMER_CONTROL_INTPEND);
}

__weak
void systick_handler(void *user)
{
    (void) user;

    systick_clear();
}
