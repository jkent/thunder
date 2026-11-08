/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "driver/uart.h"


void uart0_fifo_init(void);
int uart0_fifo_putch(int ch, bool blocking);
int uart0_fifo_getch(bool blocking);
void uart0_fifo_flush(void);
void uart0_fifo_register_stdio(void);
