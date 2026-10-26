/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>

#include "arm/irq.h"
#include "lib/io.h"
#include "mach/irq.h"
#include "mach/timer.h"

#include "systick.h"

__weak
void systick_handler(void *user)
{
    (void) user;

    io_setbits32(SYSTICK_BASE + TIMER_CONTROL, TIMER_CONTROL_INTPEND);
}

void systick_init(void)
{
    io_write32(SYSTICK_BASE + TIMER_CLKENB, TIMER_CLKENB_CLKGENENB);
    io_write32(SYSTICK_BASE + TIMER_CLKGEN, TIMER_CLKGEN_CLKDIV(191) | TIMER_CLKGEN_CLKSRCSEL(0));
    io_write32(SYSTICK_BASE + TIMER_CONTROL, TIMER_CONTROL_INTPEND | TIMER_CONTROL_INTENB);
    io_write32(SYSTICK_BASE + TIMER_COUNT, 0);
    io_write32(SYSTICK_BASE + TIMER_MATCH, 9999);
    io_setbits32(SYSTICK_BASE + TIMER_CONTROL, TIMER_CONTROL_RUN);
    irq_register(IRQN_SYSTIMER, systick_handler, NULL);
    irq_enable(IRQN_SYSTIMER);
}
