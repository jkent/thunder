/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <stdio.h>

#include "driver/uart.h"


static int _putch(const char ch, FILE *file) // NOLINT
{
    (void) file;

    if (ch == '\n') {
        uart0_putch((uint8_t)'\r', true);
    }
    uart0_putch(ch, true);
    return ch;
}

static int _getch(FILE *file) // NOLINT
{
    (void) file;

    return uart0_getch(true);
}

static int _flush(FILE *file) // NOLINT
{
    (void) file;

    uart0_flush();
    return 0;
}

// ReSharper disable once CppUseInternalLinkage
FILE _stdio = FDEV_SETUP_STREAM(_putch, _getch, _flush, _FDEV_SETUP_RW); // NOLINT
FILE *const stdin = &_stdio;
FILE *const stdout = &_stdio;
FILE *const stderr = &_stdio;
