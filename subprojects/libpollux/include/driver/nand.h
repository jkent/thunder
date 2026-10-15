/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>


#define NAND_PAGE_SIZE 512
#define NAND_SPARE_SIZE 16
#define NAND_BLOCK_PAGES 32

void nand_init(void);
void nand_reset(void);
uint32_t nand_read_id(int bank);
void nand_read_page_raw(uint32_t page, void *data, size_t len);
bool nand_write_page_raw(uint32_t page, const void *data, size_t len);
int nand_read_page(uint32_t page, void *data);
bool nand_write_page(uint32_t page, const void *data);
int nand_read_oob(uint32_t page, void *data);
bool nand_write_oob(uint32_t page, const void *data);
bool nand_erase_block(uint32_t block);
