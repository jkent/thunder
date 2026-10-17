/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "driver/nand.h"
#include "lib/macros.h"


#define CHIP0_NUM_BLOCKS 2048

void nand_chip_init(nand_chip_t *chip)
{
    if (chip->bank == 0) {
        chip->size = 256 * SZ_1M;
        chip->blocks = 2048;
        chip->block_size = 128 * SZ_1K;
        chip->pages_per_block = 64;
        chip->page_size = 2 * SZ_1K;
        chip->spare_size = 64;
        chip->columns = 2;
        chip->rows = 3;
    };
}
