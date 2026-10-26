/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdint.h>
#include <stdio.h>

#include "../../include/lib/debug.h"


void hexdump(const void *buf, const size_t size) {
    const uint8_t *p = buf;

    for (size_t i = 0; i < size; i += 16) {
        printf("%08X | ", i);
        for (size_t col = 0; col < 16; col++) {
            if (i + col < size) {
                printf("%02X ", p[col]);
            } else {
                printf("   ");
            }
            if (col % 4 == 3 && col != 15) {
                putchar(' ');
            }
        }

        printf("| ");
        for (size_t col = 0; col < 16; col++) {
            if (i + col < size) {
                if (p[col] >= 32 && p[col] < 127) {
                    putchar(p[col]);
                } else {
                    putchar('.');
                }
            } else {
                putchar(' ');
            }
        }
        p += 16;
        putchar('\n');
    }
}
