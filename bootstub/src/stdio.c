/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>

#include "early.h"


static int _putch(const char ch, FILE *file) // NOLINT
{
    (void) file;

    if (ch == '\n') {
        early_putc((uint8_t)'\r');
    }

    early_putc(ch);
    return ch;
}

static int _getch(FILE *file) // NOLINT
{
    (void) file;

    return early_getc();
}

FILE _stdio = FDEV_SETUP_STREAM(_putch, _getch, NULL, _FDEV_SETUP_RW); // NOLINT
FILE *const stdin = &_stdio;
FILE *const stdout = &_stdio;
FILE *const stderr = &_stdio;
