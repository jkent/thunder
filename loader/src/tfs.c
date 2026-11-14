/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "driver/nand.h"
#include "tfs.h"


#define TFS_MAGIC 0x12345678

typedef struct tfs_entry tfs_entry_t;
struct tfs_entry {
    char filename[64];
    uint32_t block_count;
};

typedef struct tfs tfs_t;
struct tfs {
    uint32_t magic;
    uint32_t file_count;
    tfs_entry_t entries[];
};

extern size_t nand_read_pages_skip_bad(int chip_num, void *buf, uint32_t base, size_t size, uint32_t page, size_t pages);

bool tfs_load(int chip_num, uint32_t base, size_t size, const char *filename, void *buf)
{
    chip_num = nand_get_chip(chip_num);
    if (chip_num < 0) {
        return false;
    }

    nand_chip_t *nand = &nand_chip[chip_num];
    if (nand->info == NULL) {
        return false;
    }

    tfs_t *tfs = malloc(nand->info->page_size);

    if (nand_read_pages_skip_bad(chip_num, tfs, base, size, 0, 1) == 0) {
        free(tfs);
        return false;
    }
    if (tfs->magic != TFS_MAGIC) {
        free(tfs);
        return false;
    }

    int pages = 0, page = nand->pages_per_block;

    int file;
    for (file = 0; file < tfs->file_count; file++) {
        pages = (int) tfs->entries[file].block_count * nand->pages_per_block;
        if (strncmp(filename, tfs->entries[file].filename, sizeof(tfs->entries[file].filename)) == 0) {
            break;
        }
        page += pages;
    }
    if (file >= tfs->file_count) {
        free(tfs);
        return false;
    }
    free(tfs);

    nand_read_pages_skip_bad(chip_num, buf, base, size, page, pages);
    return true;
}
