/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include "arm.h"
#include "arm/cache.h"
#include "arm/exception.h"
#include "arm/irq.h"
#include "arm/mmu.h"
#include "driver/timer.h"
#include "driver/uart.h"
#include "lib/bch.h"
#include "lib/crc32.h"


void _init(void) // NOLINT
{
    icache_enable();
    mmu_init();
    timer_init();

    uart0_flush();
    uart0_set_baud_rate(19200);
    crc32_table_init();

    exception_init();
    irq_init();
}
