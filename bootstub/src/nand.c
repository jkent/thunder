/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lib/bch.h"
#include "lib/io.h"
#include "mach/mcus.h"
#include "nand.h"


nand_chip_t nand_chip[2];
static nand_chip_t *nand;

static void wait_busy(void)
{
    // ~100ns for 384 MHz
    for (volatile int count = 0; count < 100; count++)
        ;
    while (!(io_read32(MCUS_BASE + MCUS_NFCONTROL) & MCUS_NFCONTROL_RNB))
        ;
}

static void nand_reset(void)
{
    io_write8(NAND_BASE + NAND_CMD, 0xFF);
    wait_busy();
}

static uint64_t nand_read_id(void)
{
    io_write8(NAND_BASE + NAND_CMD, 0x90);
    io_write8(NAND_BASE + NAND_ADDR, 0x00);
    return io_read32(NAND_BASE + NAND_DATA) | (uint64_t) io_read32(NAND_BASE + NAND_DATA) << 32;
}

static void send_address(int row, int col)
{
    int col_cycles = nand->info->col_cycles;
    int row_cycles = nand->info->row_cycles;

    if (col >= 0) {
        for (int i = 0; i < col_cycles; i++) {
            io_write8(NAND_BASE + NAND_ADDR, col);
            col >>= 8;
        }
    }

    if (row >= 0) {
        for (int i = 0; i < row_cycles; i++) {
            io_write8(NAND_BASE + NAND_ADDR, row);
            row >>= 8;
        }
    }
}

static void scan_bad_blocks(void)
{
    int blocks = (int) (nand->info->size / nand->info->block_size);
    int block_size = (int) (nand->info->block_size);
    int page_size = nand->info->page_size;
    int pages_per_block = block_size / page_size;
    int col_cycles = nand->info->col_cycles;

    if (!nand->bad_blocks) {
        nand->bad_blocks = malloc(blocks / 8);
        if (!nand->bad_blocks) {
            return;
        }
    }
    memset(nand->bad_blocks, 0, blocks / 8);

    for (int block = 0; block < blocks; block++) {
        for (int page = 0; page < 2; page++) {
            int row = page + block * pages_per_block;
            if (col_cycles == 1) {
                io_write8(NAND_BASE + NAND_CMD, 0x50);
            } else {
                io_write8(NAND_BASE + NAND_CMD, 0x00);
                send_address(row, page_size);
                io_write8(NAND_BASE + NAND_CMD, 0x30);
            }
            wait_busy();
            uint16_t word = io_read16(NAND_BASE + NAND_DATA);
            if (word != 0xFFFF) {
                nand->bad_blocks[block / 8] |= BIT(block % 8);
                break;
            }
        }
    }
}

static void detect_nand_chip(void)
{
    if ((nand->chip_id & ULL(0xFFFFFFFF)) == ULL(0x3F5A7CEC)) {
        /* NC600 NAND */
        static const nand_info_t info = {
            .size               = 64 * SZ_1M,
            .block_size         = 16 * SZ_1K,
            .page_size          = 512,
            .spare_size         = 16,
            .col_cycles         = 1,
            .row_cycles         = 3,
        };
        nand->info = &info;
    } else if ((nand->chip_id & 0xFF00FFFF) == ULL(0x1500DA2C)) {
        /* Didj NAND */
        static const nand_info_t info = {
            .size               = 256 * SZ_1M,
            .block_size         = 128 * SZ_1K,
            .page_size          = 2 * SZ_1K,
            .spare_size         = 64,
            .col_cycles         = 2,
            .row_cycles         = 3,
        };
        nand->info = &info;
    } else if ((nand->chip_id & ULL(0xFFFFFFFFFF)) == ULL(0x569590DC01)) {
        /* Didj-Fi NAND */
        static const nand_info_t info = {
            .size = 512 * SZ_1M,
            .block_size = 128 * SZ_1K,
            .page_size = 2 * SZ_1K,
            .spare_size = 128,
            .col_cycles = 2,
            .row_cycles = 3,
        };
        nand->info = &info;
    } else {
        return;
    }

    scan_bad_blocks();
}

static void nand_scan(int chip_num)
{
    free(nand_chip[chip_num].bad_blocks);
    memset(&nand_chip[chip_num], 0, sizeof(nand_chip[chip_num]));
    nand_chip[chip_num].chip_num = chip_num;
    nand_select(chip_num);
    nand_reset();
    nand->chip_id = nand_read_id();
    nand->last_row = -1;
    detect_nand_chip();
}

void nand_init(void)
{
    io_clrsetbits32(MCUS_BASE + MCUS_TACS, MCUS_TACS_MASK(11), MCUS_TACS_CYC(11, 0));
    io_clrsetbits32(MCUS_BASE + MCUS_TCOS, MCUS_TCOS_MASK(11), MCUS_TCOS_CYC(11, 1));
    io_clrsetbits32(MCUS_BASE + MCUS_TACCH, MCUS_TACCH_MASK(3), MCUS_TACCH_CYC(3, 3));
    io_clrsetbits32(MCUS_BASE + MCUS_TCOH, MCUS_TCOH_MASK(11), MCUS_TCOH_CYC(11, 1));
    io_clrsetbits32(MCUS_BASE + MCUS_TCAH, MCUS_TCAH_MASK(11), MCUS_TCAH_CYC(11, 0));

    for (int chip_num = 0; chip_num < 2; chip_num++) {
        nand_scan(chip_num);
    }
}

void nand_select(int chip_num)
{
    if (chip_num == 0) {
        io_clrbits32(MCUS_BASE + MCUS_NFCONTROL, MCUS_NFCONTROL_NFBANK);
    } else if (chip_num == 1) {
        io_setbits32(MCUS_BASE + MCUS_NFCONTROL, MCUS_NFCONTROL_NFBANK);
    }
    nand = &nand_chip[chip_num];
}

int nand_read_sector(int sector, void *data)
{
    int page_size = nand->info->page_size;
    int spare_size = nand->info->spare_size;
    int sectors_per_page = page_size / NAND_SECTOR_SIZE;
    int col_cycles = nand->info->col_cycles;
    int sector_idx = sector % sectors_per_page;
    int row = sector / sectors_per_page;
    int ecc_size = 8;
    int ecc_pos = spare_size / sectors_per_page * (sector_idx + 1) - ecc_size;
    uint32_t status;
    uint64_t ecc;

    if (col_cycles == 1) {
        io_write8(NAND_BASE + NAND_CMD, 0x50);
        send_address(row, ecc_pos);
        wait_busy();

        ecc = io_read64(NAND_BASE + NAND_DATA) ^ BCH_NAND_XOR_VAL;
        io_write64(MCUS_BASE + MCUS_NFORGECCL, ecc);

        io_write8(NAND_BASE + NAND_CMD, 0x00);
        send_address(row, 0);
        wait_busy();
    } else if (nand->last_row != row) {
        nand->last_row = row;
        io_write8(NAND_BASE + NAND_CMD, 0x00);
        send_address(row, page_size + ecc_pos);
        io_write8(NAND_BASE + NAND_CMD, 0x30);
        wait_busy();
    } else {
        io_write8(NAND_BASE + NAND_CMD, 0x05);
        send_address(-1, page_size + ecc_pos);
        io_write8(NAND_BASE + NAND_CMD, 0xE0);
    }

    if (col_cycles > 1) {
        ecc = io_read64(NAND_BASE + NAND_DATA) ^ BCH_NAND_XOR_VAL;
        io_write64(MCUS_BASE + MCUS_NFORGECCL, ecc);

        io_write8(NAND_BASE + NAND_CMD, 0x05);
        send_address(-1, sector_idx * NAND_SECTOR_SIZE);
        io_write8(NAND_BASE + NAND_CMD, 0xE0);
    }

    for (int i = 0; i < 512; i += 4) {
        *(uint32_t *) (data + i) = io_read32(NAND_BASE + NAND_DATA);
    }

    while (!((status = io_read32(MCUS_BASE + MCUS_NFECCSTATUS)) & MCUS_NFECCSTATUS_DECDONE))
        ;

    if (status & MCUS_NFECCSTATUS_DECERR) {
        int syn[8], errloc[4];
        uint64_t syndromes = io_read64(MCUS_BASE + MCUS_NFSYNDROME31);
        syn[0] = (int) syndromes & 0x1FFF;
        syn[2] = (int) (syndromes >> 13) & 0x1FFF;
        syn[4] = (int) (syndromes >> 32) & 0x1FFF;
        syn[6] = (int) (syndromes >> 45) & 0x1FFF;
        const int errors = bch_decode_syn(syn, errloc);
        return bch_correct(errors, errloc, data, NULL);
    }

    return 0;
}
