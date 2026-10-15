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
#include "lib/io.h"
#include "mach/mcus.h"

#include "lib/bch.h"
#include "lib/secded.h"


#define XOR_VAL 0xFFF46D462A61E316ULL

static dma_channel_t *dma;

static void nand_wait_busy(void) {
    /* Wait for tWB, ~100 ns */
    for (volatile uint32_t count = 0; count < 533; count++)
        ;
    while (!(io_read32(MCUS_BASE + MCUS_NFCONTROL) & MCUS_NFCONTROL_RNB))
        ;
}

void nand_init(void)
{
    dma = dma_alloc_channel();

    /* Configure NAND timing */
    io_clrsetbits32(MCUS_BASE + MCUS_TIMEACS, 0xC00000, 0x000000);
    io_clrsetbits32(MCUS_BASE + MCUS_TIMECOS, 0xC00000, 0x000000);
    io_clrsetbits32(MCUS_BASE + MCUS_TIMEACCH, 0xF000, 0x2000);
    io_clrsetbits32(MCUS_BASE + MCUS_TIMECOH, 0xC00000, 0x100000);
    io_clrsetbits32(MCUS_BASE + MCUS_TIMECAH, 0xC00000, 0x100000);

    nand_reset();
}

void nand_reset(void)
{
    io_write8(NAND_BASE + NAND_CMD, 0xFF);
    nand_wait_busy();
}

uint32_t nand_read_id(int bank)
{
    if (bank == 0) {
        io_clrbits32(MCUS_BASE + MCUS_NFCONTROL, MCUS_NFCONTROL_NFBANK);
    } else {
        io_setbits32(MCUS_BASE + MCUS_NFCONTROL, MCUS_NFCONTROL_NFBANK);
    }

    io_write8(NAND_BASE + NAND_CMD, 0x90);
    io_write8(NAND_BASE + NAND_ADDR, 0x00);
    return io_read32(NAND_BASE + NAND_DATA);
}

static uint64_t nand_read_ecc(void)
{
    uint64_t ecc = io_read32(NAND_BASE + NAND_DATA);
    ecc |= (uint64_t)io_read16(NAND_BASE + NAND_DATA) << 32;
    ecc |= (uint64_t)io_read8(NAND_BASE + NAND_DATA) << 48;
    ecc |= 0xFF00000000000000ULL;
    ecc ^= XOR_VAL;
    return ecc;
}

void nand_read_page_raw(const uint32_t page, void *data, size_t len)
{
    io_write8(NAND_BASE + NAND_CMD, 0x00);
    io_write8(NAND_BASE + NAND_ADDR, 0);
    io_write8(NAND_BASE + NAND_ADDR, page);
    io_write8(NAND_BASE + NAND_ADDR, page >> 8);
    io_write8(NAND_BASE + NAND_ADDR, page >> 16);
    nand_wait_busy();

    io_write32(dma->base + DMA_SRCADDR, NAND_BASE + NAND_DATA);
    io_write32(dma->base + DMA_DSTADDR, (uintptr_t)data);
    io_write16(dma->base + DMA_LENGTH, len - 1);
    io_write32(dma->base + DMA_MODE, DMA_MODE_RUN | DMA_MODE_DSTIOSIZE64 |
            DMA_MODE_SRCNOINC | DMA_MODE_SRCIOSIZE8);
    while (io_read32(dma->base + DMA_MODE) & DMA_MODE_BUSY)
        ;
    dcache_inv_range((uintptr_t)data, len);
}

bool nand_write_page_raw(const uint32_t page, const void *data, size_t len)
{
    io_write8(NAND_BASE + NAND_CMD, 0x00);
    io_write8(NAND_BASE + NAND_CMD, 0x80);
    io_write8(NAND_BASE + NAND_ADDR, 0);
    io_write8(NAND_BASE + NAND_ADDR, page);
    io_write8(NAND_BASE + NAND_ADDR, page >> 8);
    io_write8(NAND_BASE + NAND_ADDR, page >> 16);
    dcache_clean_range((uintptr_t)data, len);
    nand_wait_busy();

    io_write32(dma->base + DMA_SRCADDR, (uintptr_t)data);
    io_write32(dma->base + DMA_DSTADDR, NAND_BASE + NAND_DATA);
    io_write16(dma->base + DMA_LENGTH, len - 1);
    io_write32(dma->base + DMA_MODE, DMA_MODE_RUN | DMA_MODE_DSTIOSIZE8 |
            DMA_MODE_DSTNOINC | DMA_MODE_SRCIOSIZE64);
    while (io_read32(dma->base + DMA_MODE) & DMA_MODE_BUSY)
        ;
    nand_wait_busy();

    io_write8(NAND_BASE + NAND_CMD, 0x10);

    nand_wait_busy();
    io_write8(NAND_BASE + NAND_CMD, 0x70);
    int status = io_read8(NAND_BASE + NAND_DATA);
    if (status & 1) {
        return false;
    }

    return true;
}

int nand_read_page(const uint32_t page, void *data)
{
    io_write8(NAND_BASE + NAND_CMD, 0x50);
    io_write8(NAND_BASE + NAND_ADDR, 8);
    io_write8(NAND_BASE + NAND_ADDR, page);
    io_write8(NAND_BASE + NAND_ADDR, page >> 8);
    io_write8(NAND_BASE + NAND_ADDR, page >> 16);
    nand_wait_busy();

    uint64_t ecc = nand_read_ecc();
    io_setbits32(MCUS_BASE + MCUS_NFCONTROL, MCUS_NFCONTROL_ECCRST);

    io_write8(NAND_BASE + NAND_CMD, 0x00);
    io_write8(NAND_BASE + NAND_ADDR, 0);
    io_write8(NAND_BASE + NAND_ADDR, page);
    io_write8(NAND_BASE + NAND_ADDR, page >> 8);
    io_write8(NAND_BASE + NAND_ADDR, page >> 16);
    nand_wait_busy();

    io_write64(MCUS_BASE + MCUS_NFORGECCL, ecc);
    io_write32(dma->base + DMA_SRCADDR, NAND_BASE + NAND_DATA);
    io_write32(dma->base + DMA_DSTADDR, (uintptr_t)data);
    io_write16(dma->base + DMA_LENGTH, NAND_PAGE_SIZE - 1);
    io_write32(dma->base + DMA_MODE, DMA_MODE_RUN | DMA_MODE_DSTIOSIZE64 |
            DMA_MODE_SRCNOINC | DMA_MODE_SRCIOSIZE8);
    while (io_read32(dma->base + DMA_MODE) & DMA_MODE_BUSY)
        ;
    dcache_inv_range((uintptr_t)data, NAND_PAGE_SIZE);

    uint32_t status;
    while (!((status = io_read32(MCUS_BASE + MCUS_NFECCSTATUS)) & MCUS_NFECCSTATUS_DECDONE))
        ;
    uint64_t syndromes = io_read64(MCUS_BASE + MCUS_NFSYNDROME31);

    if (status & MCUS_NFECCSTATUS_CHECKERROR) {
        int syn[8], errloc[4];
        syn[0] = (int) syndromes & 0x1FFF;
        syn[2] = (int) (syndromes >> 13) & 0x1FFF;
        syn[4] = (int) (syndromes >> 32) & 0x1FFF;
        syn[6] = (int) (syndromes >> 45) & 0x1FFF;
        const int errors = bch_decode_syn(syn, errloc);
        return bch_correct(errors, errloc, data, NULL);
    }

    return 0;
}

bool nand_write_page(const uint32_t page, const void *data)
{
    io_write8(NAND_BASE + NAND_CMD, 0x00);
    io_write8(NAND_BASE + NAND_CMD, 0x80);
    io_write8(NAND_BASE + NAND_ADDR, 0);
    io_write8(NAND_BASE + NAND_ADDR, page);
    io_write8(NAND_BASE + NAND_ADDR, page >> 8);
    io_write8(NAND_BASE + NAND_ADDR, page >> 16);
    nand_wait_busy();

    io_setbits32(MCUS_BASE + MCUS_NFCONTROL, MCUS_NFCONTROL_ECCRST);

    dcache_clean_range((uintptr_t)data, NAND_PAGE_SIZE);
    io_write32(dma->base + DMA_SRCADDR, (uintptr_t)data);
    io_write32(dma->base + DMA_DSTADDR, NAND_BASE + NAND_DATA);
    io_write16(dma->base + DMA_LENGTH, NAND_PAGE_SIZE - 1);
    io_write32(dma->base + DMA_MODE, DMA_MODE_RUN | DMA_MODE_DSTIOSIZE8 |
            DMA_MODE_DSTNOINC | DMA_MODE_SRCIOSIZE64);
    while (io_read32(dma->base + DMA_MODE) & DMA_MODE_BUSY)
        ;
    while (!(io_read32(MCUS_BASE + MCUS_NFECCSTATUS) & MCUS_NFECCSTATUS_ENCDONE))
        ;

    const uint64_t ecc = io_read64(MCUS_BASE + MCUS_NFECCL);

    io_write64(NAND_BASE + NAND_DATA, 0xFFFFFFFFFFFFFFFFULL);
    io_write64(NAND_BASE + NAND_DATA, ecc ^ XOR_VAL);
    io_write8(NAND_BASE + NAND_CMD, 0x10);
    nand_wait_busy();

    io_write8(NAND_BASE + NAND_CMD, 0x70);
    const int status = io_read8(NAND_BASE + NAND_DATA);
    if (status & 1) {
        return false;
    }

    return true;
}

int nand_read_oob(const uint32_t page, void *data)
{
    io_write8(NAND_BASE + NAND_CMD, 0x50);
    io_write8(NAND_BASE + NAND_ADDR, 0);
    io_write8(NAND_BASE + NAND_ADDR, page);
    io_write8(NAND_BASE + NAND_ADDR, page >> 8);
    io_write8(NAND_BASE + NAND_ADDR, page >> 16);
    nand_wait_busy();

    uint64_t oob = ~io_read64(MCUS_BASE + NAND_DATA);
    const int errors = secded_decode(&oob);
    if (errors < 0) {
        return -1;
    }

    *(uint64_t *) data = secded_extract_data(oob);

    return errors;
}

bool nand_write_oob(const uint32_t page, const void *data)
{
    io_write8(NAND_BASE + NAND_CMD, 0x50);
    io_write8(NAND_BASE + NAND_CMD, 0x80);
    io_write8(NAND_BASE + NAND_ADDR, 0);
    io_write8(NAND_BASE + NAND_ADDR, page);
    io_write8(NAND_BASE + NAND_ADDR, page >> 8);
    io_write8(NAND_BASE + NAND_ADDR, page >> 16);
    nand_wait_busy();

    uint64_t oob = ~secded_encode(*(uint64_t *)data);
    io_write64(NAND_BASE + NAND_DATA, oob);
    io_write8(NAND_BASE + NAND_CMD, 0x10);

    nand_wait_busy();

    io_write8(NAND_BASE + NAND_CMD, 0x70);
    int status = io_read8(NAND_BASE + NAND_DATA);
    if (status & 1) {
        return false;
    }

    return true;
}

bool nand_erase_block(const uint32_t block)
{
    const uint32_t page = block * NAND_BLOCK_PAGES;

    io_write8(NAND_BASE + NAND_CMD, 0x60);
    io_write8(NAND_BASE + NAND_ADDR, page);
    io_write8(NAND_BASE + NAND_ADDR, page >> 8);
    io_write8(NAND_BASE + NAND_ADDR, page >> 16);
    io_write8(NAND_BASE + NAND_CMD, 0xD0);
    nand_wait_busy();

    io_write8(NAND_BASE + NAND_CMD, 0x70);
    const int status = io_read8(NAND_BASE + NAND_DATA);
    if (status & 1) {
        return false;
    }
    return true;
}
