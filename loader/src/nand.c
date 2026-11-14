/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "driver/nand.h"
#include "macros.h"
#include "sys/unistd.h"


size_t nand_read_pages_skip_bad(int chip_num, void *buf, uint32_t start, size_t size, uint32_t page, size_t pages)
{
    nand_chip_t *nand;
    uint32_t pages_read = 0;

    if ((nand = nand_acquire(chip_num, 0))) {
        uint16_t start_page = start / nand->info->page_size;
        uint16_t end_page = DIV_ROUND_UP(start + size, nand->info->page_size);
        uint32_t remaining = page;
        uint32_t offset = 0;

        while (remaining > 0 && offset <= end_page) {
            uint16_t block = (start_page + offset) / nand->pages_per_block;
            if (nand_block_is_bad(block)) {
                offset += nand->pages_per_block;
                continue;
            }
            offset += nand->pages_per_block;
            remaining -= MIN(nand->pages_per_block, remaining);
        }

        remaining = pages;
        while (remaining > 0 && offset <= end_page) {
            uint16_t block = (start_page + offset) / nand->pages_per_block;
            if (nand_block_is_bad(block)) {
                offset += nand->pages_per_block;
                continue;
            }
            do {
                nand_read_page(start_page + offset++, buf);
                buf += nand->info->page_size;
                pages_read++;
                remaining--;
            } while (offset % nand->pages_per_block && remaining > 0 && offset <= end_page);
        }
        nand_release();
    }

    return pages_read;
}
