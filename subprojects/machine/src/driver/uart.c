/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#include "driver/clock.h"
#include "driver/gpio.h"
#include "driver/uart.h"
#include "io.h"
#include "mach/uart.h"
#include "macros.h"


const static int baudrates[] = {
    9600,
    19200,
    57600,
    115200,
    230400,
    460800,
    921600,
    1228800,
    1500000,
    3000000,
};

static uint32_t find_best_baud_rate(const uint32_t baud_rate, uint32_t *best_pll, uint32_t *best_clkdiv,
        uint32_t *best_brd)
{
    int distance = INT_MAX;
    uint16_t brd = 0;

    uint32_t best_baud_rate = 0;
    *best_pll = 1;
    *best_clkdiv = 63;
    *best_brd = 65535;

    for (int pll = 2; pll-- > 0;) {
        const uint32_t pllclk = clock_get_pll(pll);
        for (uint8_t clkdiv = 64; clkdiv-- > 0;) {
            const uint32_t clk = pllclk / (clkdiv + 1);
            if (clk >= 50000000) {
                break;
            }
            brd = (clk / (baud_rate * 16)) - 1;
            if (brd == 0) {
                continue;
            }
            const uint32_t actual_baud_rate = clk / ((brd + 1) * 16);

            if (ABS((int) (baud_rate - actual_baud_rate)) < distance) {
                distance = ABS((int) (baud_rate - actual_baud_rate));
                best_baud_rate = actual_baud_rate;
                *best_pll = pll;
                *best_clkdiv = clkdiv;
                *best_brd = brd;
            }
        }
    }

    return best_baud_rate;
}

void uart0_init(void)
{
    gpio_set_function(GPIOA + 8, GPIO_FN_ALT1);
    io_write32(UART0_BASE + UART_CLKGEN, UART_CLKGEN_CLKDIV(39) | UART_CLKGEN_CLKSRCSEL(1));
    io_write16(UART0_BASE + UART_LCON, UART_LCON_SYNC_PENDCLR | UART_LCON_WORD_LEN_8);
    io_write16(UART0_BASE + UART_UCON, UART_UCON_TRANSMODE_INTPOLL | UART_UCON_RECVMODE_INTPOLL);
    io_write16(UART0_BASE + UART_BRD, 1);
}

uint32_t uart0_get_baud_rate(void)
{
    const uint32_t clkgen = io_read32(UART0_BASE + UART_CLKGEN);
    const int pll = (int) (clkgen >> 1) & 1;
    const uint32_t clkdiv = (clkgen >> 4) & 0x3f;
    const uint32_t brd = io_read16(UART0_BASE + UART_BRD);
    const uint32_t baud_rate = (clock_get_pll(pll) / (clkdiv + 1)) / ((brd + 1) * 16);
    for (int i = COUNTOF(baudrates); i-- > 0;) {
        if (baudrates[i] <= baud_rate + ((baud_rate * 20) / 100)) {
            return baudrates[i];
        }
    }
    return 0;
}

uint32_t uart0_set_baud_rate(uint32_t baud_rate)
{
    uint32_t pll, clkdiv, brd;

    baud_rate = find_best_baud_rate(baud_rate, &pll, &clkdiv, &brd);

    io_setbits32(UART0_BASE + UART_CLKENB,
            UART_CLKENB_PCLKMODE | UART_CLKENB_CLKGENENB);
    io_clrsetbits32(UART0_BASE + UART_CLKGEN, UART_CLKGEN_CLKDIV_MASK |
            UART_CLKGEN_CLKSRCSEL_MASK, UART_CLKGEN_CLKDIV(clkdiv) |
            UART_CLKGEN_CLKSRCSEL(pll));
    io_write16(UART0_BASE + UART_BRD, brd);

    return baud_rate;
}

int uart0_putch(const int ch, bool const blocking)
{
    if (blocking) {
        while (!(io_read16(UART0_BASE + UART_TRSTATUS) & UART_TRSTATUS_TXEMPTY))
            ;
    } else if (!(io_read16(UART0_BASE + UART_TRSTATUS) & UART_TRSTATUS_TXEMPTY)) {
        return -EWOULDBLOCK;
    }
    io_write8(UART0_BASE + UART_THB, ch);
    return ch;
}

int uart0_getch(const bool blocking)
{
    if (blocking) {
        while (!(io_read16(UART0_BASE + UART_TRSTATUS) & UART_TRSTATUS_RXREADY))
            ;
    } else if (!(io_read16(UART0_BASE + UART_TRSTATUS) & UART_TRSTATUS_RXREADY)) {
        return -EWOULDBLOCK;
    }

    return io_read8(UART0_BASE + UART_RHB);
}

void uart0_flush(void)
{
    while (!(io_read16(UART0_BASE + UART_TRSTATUS) & UART_TRSTATUS_TXEMPTY))
        ;
}

static void uart0_xdigit(uint32_t n)
{
    n &= 15;
    uart0_putch((n < 10 ? '0' : 'A' - 10) + (int) n, true);
}

void uart0_hex(int digits, uint32_t value)
{
    for (int i = digits; i-- > 0;) {
        uart0_xdigit(value >> (i * 4));
    }
}

void uart0_puts(const char *s)
{
    while (*s) {
        uart0_putch((uint8_t)*s++, true);
    }
}
