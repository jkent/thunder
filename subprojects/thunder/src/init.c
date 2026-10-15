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
#include "driver/nand.h"
#include "driver/spi.h"
#include "driver/timer.h"
#include "driver/uart.h"
#include "driver/uart_fifo.h"
#include "driver/udc.h"


extern void exception_init(void);

void _init(void) // NOLINT
{

    icache_enable();
    mmu_init();
    timer_init();

    exception_init();
    irq_init();
    dma_init();

    uart0_flush();
    uart0_fifo_init();
    uart0_fifo_register_stdio();
    udc_init();

    nand_init();
    spi_init();
}
