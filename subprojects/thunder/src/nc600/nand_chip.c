/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "driver/nand.h"
#include "lib/macros.h"


void nand_chip_init(nand_chip_t *chip)
{
    /* NC600 */
    if ((chip->id & ULL(0xFFFFFFFF)) == ULL(0x3F5A76EC)) {
        chip->size = 64 * SZ_1M;
        chip->blocks = 4096;
        chip->block_size = 16 * SZ_1K;
        chip->pages_per_block = 32;
        chip->page_size = 512;
        chip->spare_size = 16;
        chip->column_cycles = 1;
        chip->row_cycles = 3;
        return;
    }
}
