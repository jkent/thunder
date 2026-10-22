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
    /* Didj */
    if ((chip->id & ULL(0xFF00FFFF)) == ULL(0x1500DA2C)) {
        chip->size = 256 * SZ_1M;
        chip->blocks = 2048;
        chip->block_size = 128 * SZ_1K;
        chip->pages_per_block = 64;
        chip->page_size = 2 * SZ_1K;
        chip->spare_size = 64;
        chip->column_cycles = 2;
        chip->row_cycles = 3;
        return;
    }

    /* Didj-Fi NAND */
    if ((chip->id & ULL(0xFFFFFFFFFF)) == ULL(0x569590DC01)) {
        chip->size = 512 * SZ_1M;
        chip->blocks = 4096;
        chip->block_size = 128 * SZ_1K;
        chip->pages_per_block = 64;
        chip->page_size = 2 * SZ_1K;
        chip->spare_size = 128;
        chip->column_cycles = 2;
        chip->row_cycles = 3;
        return;
    }
}
