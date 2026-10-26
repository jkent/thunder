/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdalign.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "mach/alive.h"
#include "lib/io.h"
#include "mach/alive.h"
#include "mach/gpio.h"
#include "mach/uart.h"


extern uint8_t __binary_start[]; // NOLINT

static void latch_power(void)
{
    io_write32(ALIVE_BASE + ALIVE_PWRGATE, ALIVE_PWRGATE_NPOWERGATING);
    io_write32(ALIVE_BASE + ALIVE_GPIORST, 0);
    io_write32(ALIVE_BASE + ALIVE_GPIOSET, ALIVE_GPIO_VDDPWRON);
    io_write32(ALIVE_BASE + ALIVE_GPIOSET, 0);
    io_write32(ALIVE_BASE + ALIVE_PWRGATE, 0);
}

static void uart_init(void)
{
    /* Enable TXD pin */
    io_clrsetbits32(GPIOA_BASE + GPIO_ALTFNL, GPIO_ALTFN_MASK << (8 * 2), GPIO_ALTFN_ALTFN1 << (8 * 2));

    /* Enable both TX and RX */
    io_write16(UART0_BASE + UART_UCON, UART_UCON_TRANSMODE_INTPOLL | UART_UCON_RECVMODE_INTPOLL);
}

static void uart0_putch(const int ch)
{
    while (!(io_read16(UART0_BASE + UART_TRSTATUS) & UART_TRSTATUS_TXEMPTY))
        ;
    io_write8(UART0_BASE + UART_THB, ch);
}

static int uart0_getch(void)
{
    while (!(io_read16(UART0_BASE + UART_TRSTATUS) & UART_TRSTATUS_RXREADY))
        ;
    return io_read8(UART0_BASE + UART_RHB);
}

static void uart0_send(const void *buf, const size_t len)
{
    uint8_t sum = 0x55 + len;
    uart0_putch(len);
    for (int i = 0; i < len; i++) {
        sum += ((uint8_t *)buf)[i];
        uart0_putch(((uint8_t *)buf)[i]);
    }
    uart0_putch(sum);
}

static size_t uart0_recv(void *buf, const size_t max_len)
{
    size_t len;
    uint8_t sum;

    do {
        do {
            len = uart0_getch();
        } while (len > max_len);

        sum = 0x55 + len;

        for (int i = 0; i < len; i++) {
            ((uint8_t *)buf)[i] = uart0_getch();
            sum += ((uint8_t *)buf)[i];
        }
    } while (sum != uart0_getch());

    return len;
}

static bool match(void *left, void *right, const size_t len)
{
    for (size_t i = 0; i < len; i++) {
        if (((uint8_t *)left)[i] != ((uint8_t *)right)[i]) {
            return false;
        }
    }
    return true;
}

void _early(void) // NOLINT
{
    alignas(4) uint8_t buf[16];

    latch_power();
    uart_init();
    uart0_putch('!');

    while (true) {
        const size_t len = uart0_recv(buf, sizeof(buf));

        /* Query */
        if (len == 1 && match(buf, "?", 1)) {
            uart0_send("Ok", 2);

        /* Set baudrate */
        } else if (len == 8 && match(buf, "*b", 3)) {
            io_write16(UART0_BASE + UART_CLKGEN, *(uint16_t *) &buf[4]);
            io_write16(UART0_BASE + UART_BRD, *(uint16_t *) &buf[6]);

        /* Load rest and continue on */
        } else if (len == 12 && match(buf, "*l", 3)) {
            const uint32_t offset = *(uint32_t *) &buf[4];
            const uint32_t length = *(uint32_t *) &buf[8];
            for (uint32_t i = offset; i < offset + length; i++) {
                *(__binary_start + i) = uart0_getch();
            }
            break;
        }
    }
}
