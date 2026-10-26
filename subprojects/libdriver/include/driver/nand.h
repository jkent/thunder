/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#if USE_KERNEL
#include "ktypes.h"
#endif


#define NAND_SECTOR_SIZE 512

typedef struct nand_info nand_info_t;
struct nand_info {
    uint64_t size;
    uint32_t block_size;
    uint16_t page_size;
    uint16_t spare_size;
    uint8_t col_cycles;
    uint8_t row_cycles;
};

typedef struct nand_chip nand_chip_t;
struct nand_chip {
    uint64_t chip_id;
    const nand_info_t *info;
    uint8_t *bad_blocks;
    int last_row;
    uint8_t chip_num;
    bool argument_error;
};

extern nand_chip_t nand_chip[2];

bool nand_scan(int chip_num);
void nand_init(void);
bool nand_read_page_raw(int row, int col, void *data, size_t length);
uint8_t nand_status(void);
bool nand_erase_block(int row);
bool nand_write_page_raw(int row, int col, const void *data, size_t length);
int nand_read_sector(int sector, void *data);
bool nand_write_sector(int sector, const void *data);

#if USE_DMA && USE_KERNEL
bool nand_acquire(int chip_num, ktick_t ticks);
void nand_release(void);
#else
void nand_select(int chip_num);
#endif
