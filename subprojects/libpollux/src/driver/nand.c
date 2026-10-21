/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "arm/cache.h"
#include "driver/dma.h"
#include "driver/nand.h"
#include "driver/timer.h"
#include "kmut.h"
#include "ksem.h"
#include "stdio.h"
#include "stdlib.h"
#include "driver/irq.h"
#include "lib/io.h"
#include "mach/mcus.h"
#include "sys/queue.h"


#define STATUS_ERROR BIT(0)

static nand_chip_t *chip, nand_chip[2];
static dma_channel_t *dma;
static kmut_t mut;
static ksem_t dma_sem;

void nand_chip_init(struct nand_chip *chip);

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

static void nand_read_id(uint64_t *id)
{
    io_write8(NAND_BASE + NAND_CMD, 0x90);
    io_write8(NAND_BASE + NAND_ADDR, 0x00);
    *id = io_read32(NAND_BASE + NAND_DATA);
    *id |= (uint64_t) io_read32(NAND_BASE + NAND_DATA) << 32;
}

static void send_address(int row, int col)
{
    if (col >= 0) {
        for (int i = 0; i < chip->column_cycles; i++) {
            io_write8(NAND_BASE + NAND_ADDR, col);
            col >>= 8;
        }
    }
    if (row >= 0) {
        for (int i = 0; i < chip->row_cycles; i++) {
            io_write8(NAND_BASE + NAND_ADDR, row);
            row >>= 8;
        }
    }
}

static void scan_bad_blocks(void)
{
    uint8_t *new_bad_blocks = realloc(chip->bad_blocks, chip->blocks / 8);
    if (!new_bad_blocks) {
        return;
    }
    chip->bad_blocks = new_bad_blocks;
    memset(chip->bad_blocks, 0, chip->blocks / 8);

    for (int block = 0; block < chip->blocks; block++) {
        for (int page = 0; page < 2; page++) {
            int row = page + block * chip->pages_per_block;
            if (chip->column_cycles == 1) {
                io_write8(NAND_BASE + NAND_CMD, 0x50);
                send_address(row, 0);
            } else {
                io_write8(NAND_BASE + NAND_CMD, 0x00);
                send_address(row, chip->page_size);
                io_write8(NAND_BASE + NAND_CMD, 0x30);
            }
            wait_busy();
            uint8_t byte = io_read8(NAND_BASE + NAND_DATA);
            if (byte != 0xFF) {
                chip->bad_blocks[block / 8] |= BIT(block % 8);
                printf("Bad block %d\n", block);
                break;
            }
        }
    }
}

static void dma_complete(dma_channel_t *_dma)
{
    (void) _dma;

    ksem_give_isr(&dma_sem);
}

void nand_init(void)
{
    dma_sem.max = 1;

    dma = dma_alloc_channel();
    if (dma == NULL) {
        return;
    }
    dma->complete = dma_complete;

    /* Configure NAND timing, CYC = 96 MHz, 10.42 nS  */
    io_clrsetbits32(MCUS_BASE + MCUS_TACS, MCUS_TACS_MASK(11), MCUS_TACS_CYC(11, 0));
    io_clrsetbits32(MCUS_BASE + MCUS_TCOS, MCUS_TCOS_MASK(11), MCUS_TCOS_CYC(11, 1));
    io_clrsetbits32(MCUS_BASE + MCUS_TACCH, MCUS_TACCH_MASK(3), MCUS_TACCH_CYC(3, 3));
    io_clrsetbits32(MCUS_BASE + MCUS_TCOH, MCUS_TCOH_MASK(11), MCUS_TCOH_CYC(11, 1));
    io_clrsetbits32(MCUS_BASE + MCUS_TCAH, MCUS_TCAH_MASK(11), MCUS_TCAH_CYC(11, 0));

    for (int chip_num = 0; chip_num < 2; chip_num++) {
        nand_rescan(chip_num);
    }
}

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
    chip = &nand_chip[chip_num];
    return true;
}

void nand_release(void)
{
    chip = NULL;
    kmut_unlock(&mut);
}

bool nand_rescan(int chip_num)
{
    if (chip_num < 0 || chip_num > 1) {
        return false;
    }
    free(nand_chip[chip_num].bad_blocks);
    memset(&nand_chip[chip_num], 0, sizeof(nand_chip[chip_num]));
    nand_chip[chip_num].chip_num = chip_num;
    if (nand_acquire(chip_num, KTICK_MAX)) {
        nand_reset();
        nand_read_id(&chip->id);
        nand_chip_init(chip);
        scan_bad_blocks();
        nand_release();
        return true;
    }
    return false;
}

const nand_chip_t *nand_info(int chip_num)
{
    if (chip_num < 0 || chip_num > 1) {
        return NULL;
    }
    return &nand_chip[chip_num];
}

bool nand_read_page_raw(int row, int col, void *data, size_t length)
{
    chip->argument_error = true;
    if (row < 0 || row >= chip->pages_per_block * chip->blocks) {
        return false;
    }
    if (col < 0 || col >= chip->page_size + chip->spare_size) {
        return false;
    }
    if (length + col > chip->page_size + chip->spare_size) {
        return false;
    }
    chip->argument_error = false;

    if (chip->column_cycles == 1) {
        if (col >= chip->page_size) {
            io_write8(NAND_BASE + NAND_CMD, 0x50);
        } else {
            io_write8(NAND_BASE + NAND_CMD, (col >> 8) & 1);
        }
    } else {
        io_write8(NAND_BASE + NAND_CMD, 0x00);
    }
    send_address(row, col);
    if (chip->column_cycles > 1) {
        io_write8(NAND_BASE + NAND_CMD, 0x30);
    }
    wait_busy();

    io_write32(dma->base + DMA_SRCADDR, NAND_BASE + NAND_DATA);
    io_write32(dma->base + DMA_DSTADDR, (uintptr_t) data);
    io_write16(dma->base + DMA_LENGTH, length - 1);
    io_write32(dma->base + DMA_MODE, DMA_MODE_RUN | DMA_MODE_INTENB | DMA_MODE_INTPEND |
            DMA_MODE_DSTIOSIZE32 | DMA_MODE_SRCNOINC | DMA_MODE_SRCIOSIZE32);
    ksem_take(&dma_sem, KTICK_MAX);

    dcache_inv_range((uintptr_t) data, length);
    dsb();

    return true;
}

uint8_t nand_status(void)
{
    if (chip->argument_error) {
        return 0xff;
    }
    io_write8(NAND_BASE + NAND_CMD, 0x70);
    uint8_t status = io_read8(NAND_BASE + NAND_DATA);
    return status;
}

bool nand_erase_block(int row)
{
    chip->argument_error = true;
    if ((row < 0) || (row >= chip->pages_per_block * chip->blocks)) {
        return false;
    }
    int block = row / chip->pages_per_block;
    if (chip->bad_blocks[block / 8] & BIT(block % 8)) {
        return false;
    }
    chip->argument_error = false;

    /* perform the erase */
    io_write8(NAND_BASE + NAND_CMD, 0x60);
    send_address(row, -1);
    io_write8(NAND_BASE + NAND_CMD, 0xD0);
    wait_busy();

    return !(nand_status() & STATUS_ERROR);
}

bool nand_write_page_raw(int row, int col, const void *data, size_t length)
{
    if (row < 0 || row >= chip->pages_per_block * chip->blocks) {
        return false;
    }
    int block = row / chip->pages_per_block;
    if (chip->bad_blocks[block / 8] & BIT(block % 8)) {
        return false;
    }
    if (col < 0 || col >= chip->page_size + chip->spare_size) {
        return false;
    }
    if (length + col > chip->page_size + chip->spare_size) {
        return false;
    }

    /* send command(s) */
    if (chip->column_cycles == 1) {
        io_write8(NAND_BASE + NAND_CMD, 0x00);
    }
    io_write8(NAND_BASE + NAND_CMD, 0x80);
    send_address(row, col);

    /* write data */
    dcache_clean_range((uintptr_t) data, length);
    io_write32(dma->base + DMA_SRCADDR, (uintptr_t) data);
    io_write32(dma->base + DMA_DSTADDR, NAND_BASE + NAND_DATA);
    io_write16(dma->base + DMA_LENGTH, length - 1);
    io_write32(dma->base + DMA_MODE, DMA_MODE_RUN | DMA_MODE_INTENB | DMA_MODE_INTPEND |
             DMA_MODE_DSTNOINC | DMA_MODE_DSTIOSIZE32 | DMA_MODE_SRCIOSIZE32);
    ksem_take(&dma_sem, KTICK_MAX);

    /* start program */
    io_write8(NAND_BASE + NAND_CMD, 0x10);
    wait_busy();

    return !(nand_status() & STATUS_ERROR);
}
