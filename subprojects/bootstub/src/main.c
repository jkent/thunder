/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "early.h"


void bootstub_main(uint8_t boot_mode, uintptr_t dram_base, size_t dram_size)
{
    printf("Boot mode: %c\n", '0' + boot_mode);
}
