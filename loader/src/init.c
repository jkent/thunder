/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include "cache.h"
#include "driver/gpio.h"
#include "driver/timer.h"
#include "driver/power.h"
#include "driver/systick.h"
#include "driver/uart.h"
#include "exception.h"
#include "irq.h"
#include "mmu.h"


#define SYSTICK_HZ 100

void systick_handler(void *user)
{
    (void) user;

    systick_clear();
    power_task(SYSTICK_HZ);
}

void init(void)
{
    uart0_init();
    icache_enable();
    mmu_init();
    exception_init();
    irq_init();
    systick_init(SYSTICK_HZ);
    systick_register_irq();
    timer_init();
    enable_irqs();
}
