/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "driver/irq.h"
#include "driver/uart_fifo.h"
#include "lib/io.h"
#include "mach/uart.h"
#include "sys/errno.h"

#include "kcond.h"


#define QUEUE_SIZE 64

typedef struct queue queue_t;
struct queue {
    uint8_t buf[QUEUE_SIZE];
    volatile size_t head;
    volatile size_t tail;
};

static queue_t tx_queue, rx_queue;
static kcond_t tx_ready, rx_ready;

static size_t tx_fifo_count(void)
{
    const uint16_t fstatus = io_read16(UART0_BASE + UART_FSTATUS);
    return (fstatus & UART_FSTATUS_TX_FIFO_FULL) ? 16 :
            UART_FSTATUS_TX_FIFO_COUNT(fstatus);
}

static size_t rx_fifo_count(void)
{
    const uint16_t fstatus = io_read16(UART0_BASE + UART_FSTATUS);
    return (fstatus & UART_FSTATUS_RX_FIFO_FULL) ? 16 :
            UART_FSTATUS_RX_FIFO_COUNT(fstatus);
}

// ReSharper disable once CppParameterMayBeConstPtrOrRef
static void uart0_fifo_irq_handler(void *arg)
{
    (void) arg;
    uint8_t ch;

    const uint16_t intstatus = io_read16(UART0_BASE + UART_INTSTATUS);
    if (intstatus & UART_INTSTATUS_TXPEND) {
        while (tx_queue.head != tx_queue.tail && tx_fifo_count() < 16) {
            ch = tx_queue.buf[tx_queue.head & (sizeof(tx_queue.buf) - 1)];
            io_write16(UART0_BASE + UART_THB, ch);
            tx_queue.head++;
        }
        kcond_signal(&tx_ready);
    }
    if (intstatus & UART_INTSTATUS_RXPEND) {
        while (rx_fifo_count() != 0) {
            ch = io_read16(UART0_BASE + UART_RHB);
            rx_queue.buf[rx_queue.tail & (sizeof(rx_queue.buf) - 1)] = ch;
            if ((rx_queue.tail - rx_queue.head) < QUEUE_SIZE) {
                rx_queue.tail++;
            }
        }
        kcond_signal(&rx_ready);
    }
    io_write16(UART0_BASE + UART_INTSTATUS, intstatus);
}

void uart0_fifo_init(void)
{
    io_write16(UART0_BASE + UART_FCON, UART_FCON_TX_FIFO_TRIGGER_4 |
            UART_FCON_RX_FIFO_TRIGGER_1 | UART_FCON_TX_FIFO_RESET |
            UART_FCON_RX_FIFO_RESET | UART_FCON_FIFO_EN);
    io_setbits16(UART0_BASE + UART_LCON, UART_LCON_SYNC_PENDCLR);
    io_write16(UART0_BASE + UART_UCON, UART_UCON_RX_INT |
            UART_UCON_RX_TIMEOUT | UART_UCON_TRANSMODE_INTPOLL |
            UART_UCON_RECVMODE_INTPOLL);
    io_write16(UART0_BASE + UART_INTSTATUS, UART_INTSTATUS_MPEND |
            UART_INTSTATUS_ERRPEND | UART_INTSTATUS_RXPEND |
            UART_INTSTATUS_TXPEND);
    io_write16(UART0_BASE + UART_INTSTATUS, UART_INTSTATUS_IRQRXENB |
            UART_INTSTATUS_IRQTXENB);

    irq_register(IRQN_UART0, uart0_fifo_irq_handler, NULL);
    irq_enable(IRQN_UART0);
}

int uart0_fifo_putch(const int ch, bool blocking)
{
    if (!blocking && tx_queue.tail - tx_queue.head < QUEUE_SIZE) {
        return -EWOULDBLOCK;
    }

    if (tx_queue.tail == tx_queue.head) {
        if (tx_fifo_count() < 16) {
            io_write16(UART0_BASE + UART_THB, ch);
            return 0;
        }
    }

    if (tx_queue.tail - tx_queue.head >= QUEUE_SIZE) {
        kcond_wait(&tx_ready, NULL, KTICK_MAX);
    }

    tx_queue.buf[tx_queue.tail & (sizeof(tx_queue.buf) - 1)] = ch;
    tx_queue.tail++;
    return 0;
}

int uart0_fifo_getch(const bool blocking)
{
    if (!blocking && rx_queue.head == rx_queue.tail) {
        return -EWOULDBLOCK;
    }

    if (rx_queue.head == rx_queue.tail) {
        kcond_wait(&rx_ready, NULL, KTICK_MAX);
    }

    const uint8_t ch = rx_queue.buf[rx_queue.head & (sizeof(rx_queue.buf) - 1)];
    rx_queue.head++;
    return ch;
}

void uart0_fifo_flush(void)
{
    while (tx_queue.tail != tx_queue.head)
        ;
    while (!(io_read16(UART0_BASE + UART_TRSTATUS) & UART_TRSTATUS_TXDONE))
        ;
}

// ReSharper disable once CppParameterMayBeConstPtrOrRef
static int _putch(const char ch, FILE *file) // NOLINT
{
    (void) file;

    if (ch == '\n') {
        uart0_fifo_putch((uint8_t) '\r', true);
    }
    uart0_fifo_putch(ch, true);
    return ch;
}

// ReSharper disable once CppParameterMayBeConstPtrOrRef
static int _getch(FILE *file) // NOLINT
{
    (void) file;

    return uart0_fifo_getch(true);
}

// ReSharper disable once CppParameterMayBeConstPtrOrRef
static int _flush(FILE *file) // NOLINT
{
    (void) file;

    uart0_fifo_flush();
    return 0;
}

extern FILE _stdio; // NOLINT
void uart0_fifo_register_stdio(void)
{
    _stdio.put   = _putch;
    _stdio.get   = _getch;
    _stdio.flush = _flush;
}
