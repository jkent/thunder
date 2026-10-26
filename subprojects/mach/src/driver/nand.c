/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/queue.h>

#include "arm/cache.h"
#include "arm/irq.h"
#include "driver/nand.h"
#include "driver/timer.h"
#include "lib/bch.h"
#include "lib/io.h"
#include "mach/mcus.h"


#define STATUS_ERROR BIT(0)

nand_chip_t nand_chip[2];
static nand_chip_t *nand;

#if USE_DMA && USE_KERNEL

#include "driver/dma.h"
#include "kmut.h"
#include "ksem.h"

static kmut_t mut;
static dma_channel_t *dma;
static ksem_t dma_sem;

#endif

void nand_detect_chip(struct nand_chip *chip);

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
                send_address(row, 0);
            } else {
                io_write8(NAND_BASE + NAND_CMD, 0x00);
                send_address(row, page_size);
                io_write8(NAND_BASE + NAND_CMD, 0x30);
            }
            wait_busy();
            uint16_t word = io_read16(NAND_BASE + NAND_DATA);
            if (word != 0xFFFF) {
                nand->bad_blocks[block / 8] |= BIT(block % 8);
                printf("bad block %d\n", block);
                break;
            }
        }
    }
}

static bool detect_nand_chip(void)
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
            .size               = 512 * SZ_1M,
            .block_size         = 128 * SZ_1K,
            .page_size          = 2 * SZ_1K,
            .spare_size         = 128,
            .col_cycles         = 2,
            .row_cycles         = 3,
        };
        nand->info = &info;
    } else {
        return false;
    }

    scan_bad_blocks();
    return true;
}

#if USE_DMA && USE_KERNEL
static void dma_complete(dma_channel_t *_dma)
{
    (void) _dma;

    ksem_give_isr(&dma_sem);
}

bool nand_scan(int chip_num)
{
    bool detected = false;

    free(nand_chip[chip_num].bad_blocks);
    memset(&nand_chip[chip_num], 0, sizeof(nand_chip[chip_num]));
    nand_chip[chip_num].chip_num = chip_num;
    if (nand_acquire(chip_num, KTICK_MAX)) {
        nand_reset();
        nand->chip_id = nand_read_id();
        nand->last_row = -1;
        detected = detect_nand_chip();
        nand_release();
    }
    return detected;
}
#else

bool nand_scan(int chip_num)
{
    free(nand_chip[chip_num].bad_blocks);
    memset(&nand_chip[chip_num], 0, sizeof(nand_chip[chip_num]));
    nand_chip[chip_num].chip_num = chip_num;
    nand_select(chip_num);
    nand_reset();
    nand->chip_id = nand_read_id();
    nand->last_row = -1;
    return detect_nand_chip();
}

#endif

void nand_init(void)
{
#if USE_DMA && USE_KERNEL
    dma_sem.max = 1;

    dma = dma_alloc_channel();
    if (dma == NULL) {
        return;
    }
    dma->complete = dma_complete;
#endif

    /* Configure NAND timing, CYC = 96 MHz, 10.42 nS  */
    io_clrsetbits32(MCUS_BASE + MCUS_TACS, MCUS_TACS_MASK(11), MCUS_TACS_CYC(11, 0));
    io_clrsetbits32(MCUS_BASE + MCUS_TCOS, MCUS_TCOS_MASK(11), MCUS_TCOS_CYC(11, 1));
    io_clrsetbits32(MCUS_BASE + MCUS_TACCH, MCUS_TACCH_MASK(3), MCUS_TACCH_CYC(3, 3));
    io_clrsetbits32(MCUS_BASE + MCUS_TCOH, MCUS_TCOH_MASK(11), MCUS_TCOH_CYC(11, 1));
    io_clrsetbits32(MCUS_BASE + MCUS_TCAH, MCUS_TCAH_MASK(11), MCUS_TCAH_CYC(11, 0));

    for (int chip_num = 0; chip_num < 2; chip_num++) {
        nand_scan(chip_num);
    }
}

#if USE_DMA && USE_KERNEL
bool nand_acquire(int chip_num, ktick_t ticks)
{
    if (chip_num < 0 || chip_num > 1) {
        return false;
    }
    if (!kmut_lock(&mut, ticks)) {
        return false;
    }
    if (chip_num == 0) {
        io_clrbits32(MCUS_BASE + MCUS_NFCONTROL, MCUS_NFCONTROL_NFBANK);
    } else {
        io_setbits32(MCUS_BASE + MCUS_NFCONTROL, MCUS_NFCONTROL_NFBANK);
    }
    nand = &nand_chip[chip_num];
    return true;
}

void nand_release(void)
{
    nand = NULL;
    kmut_unlock(&mut);
}

#else

void nand_select(int chip_num)
{
    if (chip_num == 0) {
        io_clrbits32(MCUS_BASE + MCUS_NFCONTROL, MCUS_NFCONTROL_NFBANK);
    } else if (chip_num == 1) {
        io_setbits32(MCUS_BASE + MCUS_NFCONTROL, MCUS_NFCONTROL_NFBANK);
    } else {
        nand = NULL;
        return;
    }
    nand = &nand_chip[chip_num];
}
#endif

bool nand_read_page_raw(int row, int col, void *data, size_t length)
{
    int block_size = (int) nand->info->block_size;
    int blocks = (int) (nand->info->size / block_size);
    int page_size = nand->info->page_size;
    int pages_per_block = block_size / page_size;
    int spare_size = nand->info->spare_size;
    int col_cycles = nand->info->col_cycles;

    nand->argument_error = true;
    if (row < 0 || row >= pages_per_block * blocks) {
        return false;
    }
    if (col < 0 || col >= page_size + spare_size) {
        return false;
    }
    if (length + col > page_size + spare_size) {
        return false;
    }
    nand->argument_error = false;

    if (col_cycles == 1) {
        if (col >= page_size) {
            io_write8(NAND_BASE + NAND_CMD, 0x50);
        } else {
            io_write8(NAND_BASE + NAND_CMD, (col >> 8) & 1);
        }
    } else {
        io_write8(NAND_BASE + NAND_CMD, 0x00);
    }
    send_address(row, col);
    if (col_cycles > 1) {
        io_write8(NAND_BASE + NAND_CMD, 0x30);
    }
    wait_busy();
    nand->last_row = row;

    /* read page data */
#if USE_DMA && USE_KERNEL

    io_write32(dma->base + DMA_SRCADDR, NAND_BASE + NAND_DATA);
    io_write32(dma->base + DMA_DSTADDR, (uintptr_t) data);
    io_write16(dma->base + DMA_LENGTH, length - 1);
    io_write32(dma->base + DMA_MODE, DMA_MODE_RUN | DMA_MODE_INTENB | DMA_MODE_INTPEND |
            DMA_MODE_DSTIOSIZE32 | DMA_MODE_SRCNOINC | DMA_MODE_SRCIOSIZE32);
    ksem_take(&dma_sem, KTICK_MAX);

    dcache_inv_range((uintptr_t) data, length);
    dwb();

#else

    for (int i = 0; i < length; i += 4) {
        *(uint32_t *) (data + i) = io_read32(NAND_BASE + NAND_DATA);
    }

#endif

    return true;
}

uint8_t nand_status(void)
{
    if (nand->argument_error) {
        return 0xff;
    }
    io_write8(NAND_BASE + NAND_CMD, 0x70);
    uint8_t status = io_read8(NAND_BASE + NAND_DATA);
    return status;
}

bool nand_erase_block(int row)
{
    int block_size = (int) nand->info->block_size;
    int blocks = (int) (nand->info->size / block_size);
    int page_size = nand->info->page_size;
    int pages_per_block = block_size / page_size;

    nand->argument_error = true;
    if ((row < 0) || (row >= pages_per_block * blocks)) {
        return false;
    }
    int block = row / pages_per_block;
    if (nand->bad_blocks[block / 8] & BIT(block % 8)) {
        return false;
    }
    nand->argument_error = false;

    /* perform the erase */
    io_write8(NAND_BASE + NAND_CMD, 0x60);
    send_address(row, -1);
    io_write8(NAND_BASE + NAND_CMD, 0xD0);
    wait_busy();

    return !(nand_status() & STATUS_ERROR);
}

bool nand_write_page_raw(int row, int col, const void *data, size_t length)
{
    int block_size = (int) nand->info->block_size;
    int blocks = (int) (nand->info->size / block_size);
    int page_size = nand->info->page_size;
    int pages_per_block = block_size / page_size;
    int spare_size = nand->info->spare_size;
    int col_cycles = nand->info->col_cycles;

    if (row < 0 || row >= pages_per_block * blocks) {
        return false;
    }
    int block = row / pages_per_block;
    if (nand->bad_blocks[block / 8] & BIT(block % 8)) {
        return false;
    }
    if (col < 0 || col >= page_size + spare_size) {
        return false;
    }
    if (length + col > page_size + spare_size) {
        return false;
    }

    /* send command(s) */
    if (col_cycles == 1) {
        io_write8(NAND_BASE + NAND_CMD, 0x00);
    }
    io_write8(NAND_BASE + NAND_CMD, 0x80);
    send_address(row, col);
    nand->last_row = -1;

    /* write data */
#if USE_DMA && USE_KERNEL

    dcache_clean_range((uintptr_t) data, length);
    dwb();
    io_write32(dma->base + DMA_SRCADDR, (uintptr_t) data);
    io_write32(dma->base + DMA_DSTADDR, NAND_BASE + NAND_DATA);
    io_write16(dma->base + DMA_LENGTH, length - 1);
    io_write32(dma->base + DMA_MODE, DMA_MODE_RUN | DMA_MODE_INTENB | DMA_MODE_INTPEND |
             DMA_MODE_DSTNOINC | DMA_MODE_DSTIOSIZE32 | DMA_MODE_SRCIOSIZE32);
    ksem_take(&dma_sem, KTICK_MAX);

#else

    for (int i = 0; i < length; i += 4) {
        io_write32(NAND_BASE + NAND_DATA, *(uint32_t *) (data + i));
    }

#endif

    /* start program */
    io_write8(NAND_BASE + NAND_CMD, 0x10);
    wait_busy();

    return !(nand_status() & STATUS_ERROR);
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

    /* if small block, load page and load and fill ECC */
    if (col_cycles == 1) {
        io_write8(NAND_BASE + NAND_CMD, 0x50);
        send_address(row, ecc_pos);
        wait_busy();

        ecc = io_read64(NAND_BASE + NAND_DATA) ^ BCH_NAND_XOR_VAL;
        io_write64(MCUS_BASE + MCUS_NFORGECCL, ecc);

        io_write8(NAND_BASE + NAND_CMD, 0x00);
        send_address(row, 0);
        wait_busy();
    /* else if large block and required page is not last, load it and seek to ECC */
    } else if (nand->last_row != row) {
        io_write8(NAND_BASE + NAND_CMD, 0x00);
        send_address(row, page_size + ecc_pos);
        io_write8(NAND_BASE + NAND_CMD, 0x30);
        wait_busy();
        nand->last_row = row;
    /* else seek to our ECC */
    } else {
        io_write8(NAND_BASE + NAND_CMD, 0x05);
        send_address(-1, page_size + ecc_pos);
        io_write8(NAND_BASE + NAND_CMD, 0xE0);
    }

    /* if large block, load ECC and seek to sector */
    if (col_cycles > 1) {
        ecc = io_read64(NAND_BASE + NAND_DATA) ^ BCH_NAND_XOR_VAL;
        io_write64(MCUS_BASE + MCUS_NFORGECCL, ecc);

        io_write8(NAND_BASE + NAND_CMD, 0x05);
        send_address(-1, sector_idx * NAND_SECTOR_SIZE);
        io_write8(NAND_BASE + NAND_CMD, 0xE0);
    }

    /* write sector data */
#if USE_DMA && USE_KERNEL

    dcache_clean_range((uintptr_t) data, NAND_SECTOR_SIZE);
    dwb();
    io_write32(dma->base + DMA_SRCADDR, (uintptr_t) data);
    io_write32(dma->base + DMA_DSTADDR, NAND_BASE + NAND_DATA);
    io_write16(dma->base + DMA_LENGTH, NAND_SECTOR_SIZE - 1);
    io_write32(dma->base + DMA_MODE, DMA_MODE_RUN | DMA_MODE_INTENB | DMA_MODE_INTPEND |
             DMA_MODE_DSTNOINC | DMA_MODE_DSTIOSIZE32 | DMA_MODE_SRCIOSIZE32);
    ksem_take(&dma_sem, KTICK_MAX);

#else

    for (int i = 0; i < NAND_SECTOR_SIZE; i += 8) {
        *(uint64_t *) (data + i) = io_read64(NAND_BASE + NAND_DATA);
    }

#endif

    /* wait for syndrome decoder to finish */
    while (!((status = io_read32(MCUS_BASE + MCUS_NFECCSTATUS)) & MCUS_NFECCSTATUS_DECDONE))
        ;

    /* correct any errors */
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

bool nand_write_sector(int sector, const void *data)
{
    int block_size = (int) nand->info->block_size;
    int blocks = (int) (nand->info->size / block_size);
    int page_size = nand->info->page_size;
    int pages_per_block = block_size / page_size;
    int sectors_per_page = page_size / NAND_SECTOR_SIZE;
    int row = sector / sectors_per_page;
    int block = row / pages_per_block;

    if (block < 0 || block > blocks) {
        return false;
    }

    if (nand->bad_blocks[block / 8] & BIT(block % 8)) {
        return false;
    }

    int ecc_size = 8;
    int sector_idx = sector % sectors_per_page;
    int data_pos = sector_idx * NAND_SECTOR_SIZE;
    int spare_size = nand->info->spare_size;
    int ecc_pos = spare_size / sectors_per_page * (sector_idx + 1) - ecc_size;
    int col_cycles = nand->info->col_cycles;

    /* send command(s) */
    if (col_cycles == 1) {
        io_write8(NAND_BASE + NAND_CMD, 0x00);
    }
    io_write8(NAND_BASE + NAND_CMD, 0x80);
    send_address(row, data_pos);
    nand->last_row = -1;

    /* write data */
#if USE_DMA && USE_KERNEL

    dcache_clean_range((uintptr_t) data, NAND_SECTOR_SIZE);
    dwb();
    io_write32(dma->base + DMA_SRCADDR, (uintptr_t) data);
    io_write32(dma->base + DMA_DSTADDR, NAND_BASE + NAND_DATA);
    io_write16(dma->base + DMA_LENGTH, NAND_SECTOR_SIZE - 1);
    io_write32(dma->base + DMA_MODE, DMA_MODE_RUN | DMA_MODE_INTENB | DMA_MODE_INTPEND |
             DMA_MODE_DSTNOINC | DMA_MODE_DSTIOSIZE32 | DMA_MODE_SRCIOSIZE32);
    ksem_take(&dma_sem, KTICK_MAX);

#else

    for (int i = 0; i < NAND_SECTOR_SIZE; i += 8) {
        io_write64(NAND_BASE + NAND_DATA, *(uint64_t *) (data + i));
    }

#endif

    /* wait for ECC decoder to finish and read our ECC */
    while (!(io_read32(MCUS_BASE + MCUS_NFECCSTATUS) & MCUS_NFECCSTATUS_ENCDONE))
        ;
    uint64_t ecc = io_read64(MCUS_BASE + MCUS_NFECCL);

    if (col_cycles == 1) {
        /* increment pointer to ecc_pos */
        for (int col = 0; col < ecc_pos; col += 4) {
            io_write32(NAND_BASE + NAND_DATA, 0xFFFFFFFF);
        }
    } else {
        /* set pointer to ecc_pos */
        io_write8(NAND_BASE + NAND_CMD, 0x85);
        send_address(-1, page_size + ecc_pos);
    }

    /* write out ECC */
    io_write64(NAND_BASE + NAND_DATA, ecc ^ BCH_NAND_XOR_VAL);

    /* start program operation */
    io_write8(NAND_BASE + NAND_CMD, 0x10);
    wait_busy();

    return !(nand_status() & STATUS_ERROR);
}
