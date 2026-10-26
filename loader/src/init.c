/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>

#include "arm.h"
#include "arm/cache.h"
#include "arm/exception.h"
#include "arm/irq.h"
#include "arm/mmu.h"
#include "driver/timer.h"
#include "driver/power.h"
#include "driver/systick.h"
#include "lib/io.h"
#include "lib/macros.h"
#include "mach/gpio.h"
#include "mach/timer.h"
#include "mach/uart.h"

#include "early.h"


#define SYSTICK_HZ 100

#define DOWN_PORT   GPIOC_BASE
#define DOWN_PIN    3

void systick_handler(void *user)
{
    (void) user;

    systick_clear();
    power_task(SYSTICK_HZ);
}

void uart_init(void)
{
    io_clrsetbits32(GPIOA_BASE + GPIO_ALTFNL, 3 << 16, 1 << 16);
    io_write32(UART0_BASE + UART_CLKGEN, UART_CLKGEN_CLKDIV(39) | UART_CLKGEN_CLKSRCSEL(1));
    io_write16(UART0_BASE + UART_LCON, UART_LCON_SYNC_PENDCLR | UART_LCON_WORD_LEN_8);
    io_write16(UART0_BASE + UART_UCON, UART_UCON_TRANSMODE_INTPOLL | UART_UCON_RECVMODE_INTPOLL);
    io_write16(UART0_BASE + UART_BRD, 1);
}

void init(void)
{
    uart_init();
    icache_enable();
    mmu_init();
    exception_init();
    irq_init();
    systick_init(SYSTICK_HZ);
    systick_register_irq();
    timer_init();
    cpsr_clear(CPSR_I);

    if (early_data.boot_mode != BOOT_MODE_UART) {
        uart_init();
        if (!(io_read32(DOWN_PORT + GPIO_PAD) & BIT(DOWN_PIN))) {
            puts("UART boot");
            uart_boot();
        }
    }
}
