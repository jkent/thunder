/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdint.h>

uint32_t uart0_get_baud_rate(void);
uint32_t uart0_set_baud_rate(uint32_t baud_rate);

void uart0_init(void);
int uart0_putch(int ch, bool const blocking);
int uart0_getch(bool blocking);
void uart0_flush(void);
void uart0_puts(const char *s);
void uart0_hex(int digits, uint32_t value);
