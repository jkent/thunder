/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once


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
};

extern nand_chip_t nand_chip[2];

void nand_init(void);
void nand_select(int chip_num);
nand_chip_t *nand_get_chip(int chip_num);
int nand_read_sector(int sector, void *data);
