/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */


#include <stdint.h>

#include "arm/cache.h"
#include "arm/mmu.h"
#include "driver/clock.h"
#include "driver/dma.h"
#include "driver/dram.h"
#include "driver/irq.h"
#include "driver/spi.h"
#include "driver/timer.h"
#include "driver/uart.h"
#include "driver/uart_fifo.h"
#include "driver/udc.h"


void _init(void) // NOLINT
{
    icache_enable();
    mmu_init();
    timer_init();

    uart0_flush();
    // const uint32_t baud_rate = uart0_get_baud_rate();
    // dram_init();
    // clock_init();
    // uart0_set_baud_rate(baud_rate);

    irq_init();
    dma_init();

    uart0_fifo_init();
    uart0_fifo_register_stdio();
    // udc_init();

    spi_init();
}
