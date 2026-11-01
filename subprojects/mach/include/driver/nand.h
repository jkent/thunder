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

#define NAND_STATUS_FAIL    BIT(0)
#define NAND_STATUS_READY   BIT(6)
#define NAND_STATUS_NO_WP   BIT(7)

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
    uint64_t raw_size;
    uint32_t raw_block_size;
    uint32_t total_pages;
    uint16_t total_blocks;
    uint16_t raw_page_size;
    uint16_t pages_per_block;
    const nand_info_t *info;
    uint8_t *bad_blocks;
    uint8_t chip_num;
};

extern nand_chip_t nand_chip[2];

bool nand_scan(int chip_num);
void nand_init(void);
uint8_t nand_status(void);
bool nand_erase_block(uint16_t block);
bool nand_read_page_raw(uint32_t page, void *data);
bool nand_write_page_raw(uint32_t page, const void *data);
bool nand_read_page(uint32_t page, void *data);
bool nand_write_page(uint32_t page, const void *data);

#if USE_DMA && USE_KERNEL
nand_chip_t *nand_acquire(int chip_num, ktick_t ticks);
void nand_release(void);
#else
nand_chip_t *nand_select(int chip_num);
#endif
