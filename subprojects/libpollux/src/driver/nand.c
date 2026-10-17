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


static nand_chip_t *chip, nand_chip[2];
static dma_channel_t *dma;
static kmut_t mut;
static ksem_t dma_sem;

void nand_chip_init(struct nand_chip *chip);

static void wait_busy(void)
{
    for (volatile int i = 0; i < 1000; i++)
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
        for (int i = 0; i < chip->columns; i++) {
            io_write8(NAND_BASE + NAND_ADDR, col >> (i * 8));
        }
    }
    if (row >= 0) {
        for (int i = 0; i < chip->rows; i++) {
            io_write8(NAND_BASE + NAND_ADDR, row >> (i * 8));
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

    for (int block = 0; block < chip->blocks; block++) {
        for (int page = 0; page < 2; page++) {
            int row = page + block * chip->pages_per_block;
            io_write8(NAND_BASE + NAND_CMD, 0x00);
            send_address(row, chip->page_size);
            io_write8(NAND_BASE + NAND_CMD, 0x30);
            wait_busy();
            uint8_t byte = io_read8(NAND_BASE + NAND_DATA);
            if (byte != 0xFF) {
                chip->bad_blocks[block / 8] |= BIT(block % 8);
                printf("block %d bad\n", block);
            } else {
                chip->bad_blocks[block / 8] &= ~BIT(block % 8);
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
    io_clrsetbits32(MCUS_BASE + MCUS_TACCH, MCUS_TACCH_MASK(3), MCUS_TACCH_CYC(3, 2));
    io_clrsetbits32(MCUS_BASE + MCUS_TCOH, MCUS_TCOH_MASK(11), MCUS_TCOH_CYC(11, 1));
    io_clrsetbits32(MCUS_BASE + MCUS_TCAH, MCUS_TCAH_MASK(11), MCUS_TCAH_CYC(11, 0));

    for (int bank = 0; bank < 2; bank++) {
        nand_rescan(bank);
    }
}

bool nand_acquire(int bank, ktick_t ticks)
{
    if (bank < 0 || bank > 1) {
        return false;
    }
    if (!kmut_lock(&mut, ticks)) {
        return false;
    }
    if (bank == 0) {
        io_clrbits32(MCUS_BASE + MCUS_NFCONTROL, MCUS_NFCONTROL_NFBANK);
    } else {
        io_setbits32(MCUS_BASE + MCUS_NFCONTROL, MCUS_NFCONTROL_NFBANK);
    }
    chip = &nand_chip[bank];
    return true;
}

void nand_release(void)
{
    chip = NULL;
    kmut_unlock(&mut);
}

bool nand_rescan(int bank)
{
    if (bank < 0 || bank > 1) {
        return false;
    }
    memset(&nand_chip[bank], 0, sizeof(nand_chip[bank]));
    nand_chip[bank].bank = bank;
    if (nand_acquire(bank, KTICK_MAX)) {
        nand_reset();
        nand_read_id(&chip->id);
        nand_chip_init(chip);
        scan_bad_blocks();
        nand_release();
        return true;
    }
    return false;
}

const nand_chip_t *nand_info(int bank)
{
    if (bank < 0 || bank > 1) {
        return NULL;
    }
    return &nand_chip[bank];
}

bool nand_read_page_raw(int row, int col, void *data, size_t len)
{
    io_write8(NAND_BASE + NAND_CMD, 0x00);
    send_address(row, col);
    io_write8(NAND_BASE + NAND_CMD, 0x30);
    wait_busy();

    io_write32(dma->base + DMA_SRCADDR, NAND_BASE + NAND_DATA);
    io_write32(dma->base + DMA_DSTADDR, (uintptr_t)data);
    io_write16(dma->base + DMA_LENGTH, len - 1);
    io_write32(dma->base + DMA_MODE, DMA_MODE_RUN | DMA_MODE_INTENB | DMA_MODE_INTPEND |
            DMA_MODE_DSTIOSIZE32 | DMA_MODE_SRCNOINC | DMA_MODE_SRCIOSIZE32);
    ksem_take(&dma_sem, KTICK_MAX);

    dcache_inv_range((uintptr_t)data, len);
    dsb();

    return true;
}
