/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "ktypes.h"


typedef struct nand_chip nand_chip_t;
struct nand_chip {
    uint64_t id;
    uint64_t size;
    uint32_t blocks;
    uint32_t block_size;
    uint8_t *bad_blocks;
    uint16_t pages_per_block;
    uint16_t page_size;
    uint16_t spare_size;
    uint8_t chip_num;
    uint8_t row_cycles;
    uint8_t column_cycles;
    bool argument_error;
};

void nand_init(void);
bool nand_acquire(int chip_num, ktick_t ticks);
void nand_release(void);
bool nand_rescan(int chip_num);
const nand_chip_t *nand_info(int chip_num);
bool nand_read_page_raw(int row, int col, void *data, size_t length);
uint8_t nand_status(void);
bool nand_erase_block(int row);
bool nand_write_page_raw(int row, int col, const void *data, size_t length);
