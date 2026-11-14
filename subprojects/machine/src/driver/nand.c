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

#include "arm.h"
#include "cache.h"
#include "driver/nand.h"
#include "driver/timer.h"
#include "io.h"
#include "irq.h"
#include "mach/mcus.h"
#include "math.h"

#if USE_HWECC
#include "lib/bch.h"
#define ECC_SIZE BCH_CODE_SIZE + 1
#else
#include "lib/secded.h"
#define ECC_SIZE SECDED_CODE_SIZE
#endif


nand_chip_t nand_chip[2];
static nand_chip_t *nand;

#if USE_FREERTOS

#include "driver/dma.h"

#include "FreeRTOS.h"
#include "semphr.h"

static dma_channel_t *dma;

SemaphoreHandle_t mut;
SemaphoreHandle_t dma_sem;

#endif

void nand_detect_chip(struct nand_chip *chip);

static void wait_busy(void)
{
    // ~100ns for 384 MHz
    for (volatile int count = 0; count < 200; count++)
        ;
    uint32_t start = timer_get_us();
    while (!(io_read32(MCUS_BASE + MCUS_NFCONTROL) & MCUS_NFCONTROL_RNB)) {
        if (timer_get_us() - start > 10000) {
            break;
        }
    }
}

static void nand_select_chip(int chip_num)
{
    chip_num = nand_get_chip(chip_num);
    nand = chip_num < 0 ? NULL : &nand_chip[chip_num];
    if (chip_num == 0) {
        io_clrbits32(MCUS_BASE + MCUS_NFCONTROL, MCUS_NFCONTROL_NFBANK);
    }
    if (chip_num == 1) {
        io_setbits32(MCUS_BASE + MCUS_NFCONTROL, MCUS_NFCONTROL_NFBANK);
    }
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
    if (col >= 0) {
        for (int i = 0; i < nand->info->col_cycles; i++) {
            io_write8(NAND_BASE + NAND_ADDR, col);
            col >>= 8;
        }
    }

    if (row >= 0) {
        for (int i = 0; i < nand->info->row_cycles; i++) {
            io_write8(NAND_BASE + NAND_ADDR, row);
            row >>= 8;
        }
    }
}

static void scan_bad_blocks(void)
{
    if (nand->bad_blocks == NULL) {
        nand->bad_blocks = malloc(nand->total_blocks / 8);
        if (nand->bad_blocks == NULL) {
            return;
        }
    }
    memset(nand->bad_blocks, 0, nand->total_blocks / 8);

    for (int block = 0; block < nand->total_blocks; block++) {
        for (int page = 0; page < 2; page++) {
            int row = page + block * nand->pages_per_block;
            if (nand->info->col_cycles == 1) {
                io_write8(NAND_BASE + NAND_CMD, 0x50);
                send_address(row, 0);
            } else {
                io_write8(NAND_BASE + NAND_CMD, 0x00);
                send_address(row, nand->info->page_size);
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

    nand->total_blocks = nand->info->size / nand->info->block_size;
    nand->total_pages = nand->info->size / nand->info->page_size;
    nand->pages_per_block = nand->info->block_size / nand->info->page_size;
    nand->raw_page_size = nand->info->page_size + nand->info->spare_size;
    nand->raw_block_size = nand->raw_page_size * nand->pages_per_block;
    nand->raw_size = nand->raw_block_size * nand->total_blocks;

    scan_bad_blocks();
    return true;
}

#if USE_FREERTOS
static void dma_complete(dma_channel_t *_dma)
{
    (void) _dma;

    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    xSemaphoreGiveFromISR(dma_sem, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}
#endif

void nand_init(void)
{
#if USE_FREERTOS
    mut = xSemaphoreCreateMutex();
    dma_sem = xSemaphoreCreateBinary();

    dma = dma_alloc_channel();
    if (dma == NULL) {
        return;
    }
    dma->complete = dma_complete;
#endif

    /* Configure NAND timing, CYC = 96 MHz, 10.42 nS  */
    io_clrsetbits32(MCUS_BASE + MCUS_TACS, MCUS_TACS_MASK(11), MCUS_TACS_CYC(11, 1));
    io_clrsetbits32(MCUS_BASE + MCUS_TCOS, MCUS_TCOS_MASK(11), MCUS_TCOS_CYC(11, 1));
    io_clrsetbits32(MCUS_BASE + MCUS_TACCH, MCUS_TACCH_MASK(3), MCUS_TACCH_CYC(3, 2));
    io_clrsetbits32(MCUS_BASE + MCUS_TCOH, MCUS_TCOH_MASK(11), MCUS_TCOH_CYC(11, 1));
    io_clrsetbits32(MCUS_BASE + MCUS_TCAH, MCUS_TCAH_MASK(11), MCUS_TCAH_CYC(11, 1));

    for (int chip_num = 0; chip_num < 2; chip_num++) {
        nand_scan(chip_num);
    }
}

bool nand_block_is_bad(uint16_t block)
{
    if (nand == NULL || nand->info == NULL || block >= nand->total_blocks) {
        return true;
    }
    return !!(nand->bad_blocks[block / 8] & BIT(block % 8));
}

int nand_get_chip(int chip_num)
{
    if (chip_num < 0) {
        return -1;
    }
    if (chip_num & 2) {
        // TODO: fix for shadow = 0
        chip_num = !(*(uint16_t *) 0xA8000000 >> 7 & 1) ^ (chip_num & 1);
    }
    return chip_num & 1;
}

bool nand_scan(int chip_num)
{
    bool detected = false;
    if (nand != NULL) {
        return detected;
    }
    chip_num = nand_get_chip(chip_num);
    nand_select_chip(chip_num);
    if (nand == NULL) {
        return detected;
    }
    nand->chip_num = chip_num;
    free(nand->bad_blocks);
    memset(nand, 0, sizeof(*nand));
    nand_reset();
    nand->chip_id = nand_read_id();
    detected = detect_nand_chip();
    nand_release();
    nand_select_chip(-1);
    return detected;
}

nand_chip_t *nand_acquire(int chip_num, uint32_t ticks)
{
    chip_num = nand_get_chip(chip_num);
    if (chip_num < 0) {
        nand_release();
        return NULL;
    }
#if USE_FREERTOS
    if (!xSemaphoreTake(mut, ticks)) {
        return NULL;
    }
#endif
    nand_select_chip(chip_num);
    return nand;
}

void nand_release(void)
{
    nand_select_chip(-1);
#if USE_FREERTOS
    xSemaphoreGive(mut);
#endif
}

uint8_t nand_status(void)
{
    io_write8(NAND_BASE + NAND_CMD, 0x70);
    uint8_t status = io_read8(NAND_BASE + NAND_DATA);
    return status;
}

bool nand_erase_block(uint16_t block)
{
    if (nand_block_is_bad(block)) {
        return false;
    }

    /* perform the erase */
    io_write8(NAND_BASE + NAND_CMD, 0x60);
    send_address((int) block * nand->pages_per_block, -1);
    io_write8(NAND_BASE + NAND_CMD, 0xD0);
    wait_busy();

    return !(nand_status() & NAND_STATUS_FAIL);
}

bool nand_read_page_raw(uint32_t page, void *data)
{
    if (page >= nand->total_pages) {
        return false;
    }

    if (nand->info->col_cycles == 1) {
        io_write8(NAND_BASE + NAND_CMD, 0x50);
    } else {
        io_write8(NAND_BASE + NAND_CMD, 0x00);
    }
    send_address((int) page, 0);
    if (nand->info->col_cycles > 1) {
        io_write8(NAND_BASE + NAND_CMD, 0x30);
    }
    wait_busy();

    /* read page data */
#if USE_FREERTOS
    io_write32(dma->base + DMA_SRCADDR, NAND_BASE + NAND_DATA);
    io_write32(dma->base + DMA_DSTADDR, (uintptr_t) data);
    io_write16(dma->base + DMA_LENGTH, nand->raw_page_size - 1);
    io_write32(dma->base + DMA_MODE, DMA_MODE_RUN | DMA_MODE_INTENB | DMA_MODE_INTPEND |
            DMA_MODE_DSTIOSIZE32 | DMA_MODE_SRCNOINC | DMA_MODE_SRCIOSIZE32);
    if (xSemaphoreTake(dma_sem, pdMS_TO_TICKS(1000)) == pdFAIL) {
        return false;
    }
    dcache_inv_range((uintptr_t) data, nand->raw_page_size);
#else
    for (int i = 0; i < nand->raw_page_size; i += 4) {
        *(uint32_t *) (data + i) = io_read32(NAND_BASE + NAND_DATA);
    }
#endif

    return true;
}

bool nand_write_page_raw(uint32_t page, const void *data)
{
    if (page >= nand->total_pages) {
        return false;
    }

    int block = (int) (page / nand->pages_per_block);
    if (nand_block_is_bad(block)) {
        return false;
    }

    /* send command(s) */
    if (nand->info->col_cycles == 1) {
        io_write8(NAND_BASE + NAND_CMD, 0x00);
    }
    io_write8(NAND_BASE + NAND_CMD, 0x80);
    send_address((int) page, 0);

    /* write data */
#if USE_FREERTOS
    dcache_clean_range((uintptr_t) data, nand->raw_page_size);
    io_write32(dma->base + DMA_SRCADDR, (uintptr_t) data);
    io_write32(dma->base + DMA_DSTADDR, NAND_BASE + NAND_DATA);
    io_write16(dma->base + DMA_LENGTH, nand->raw_page_size - 1);
    io_write32(dma->base + DMA_MODE, DMA_MODE_RUN | DMA_MODE_INTENB | DMA_MODE_INTPEND |
             DMA_MODE_DSTNOINC | DMA_MODE_DSTIOSIZE32 | DMA_MODE_SRCIOSIZE32);
    if (xSemaphoreTake(dma_sem, pdMS_TO_TICKS(1000)) == pdFAIL) {
        return false;
    }
#else
    for (int i = 0; i < nand->raw_page_size; i += 4) {
        io_write32(NAND_BASE + NAND_DATA, *(uint32_t *) (data + i));
    }
#endif

    /* start program */
    io_write8(NAND_BASE + NAND_CMD, 0x10);
    wait_busy();

    return !(nand_status() & NAND_STATUS_FAIL);
}

bool nand_read_page(uint32_t page, void *data)
{
    int sectors = nand->info->page_size / NAND_SECTOR_SIZE;
#if USE_HWECC
    uint32_t status;
    uint64_t ecc;
#else
    uint8_t ecc_read[ECC_SIZE * 2],  ecc_calc[ECC_SIZE * 2];
#endif

    if (nand->info->col_cycles > 1) {
#if USE_HWECC
        int ecc_pos = nand->info->spare_size / sectors - ECC_SIZE;
#else
        int ecc_pos = nand->info->spare_size - ECC_SIZE * 2 * sectors;
#endif
        /* preload page if large block */
        io_write8(NAND_BASE + NAND_CMD, 0x00);
        send_address((int) page, nand->info->page_size + ecc_pos);
        io_write8(NAND_BASE + NAND_CMD, 0x30);
        wait_busy();
    }

    for (int sector = 0; sector < sectors; sector++) {
#if USE_HWECC
        int ecc_pos = nand->info->spare_size / sectors * (sector + 1) - ECC_SIZE;
#else
        int ecc_pos = nand->info->spare_size - ECC_SIZE * 2 * sectors + ECC_SIZE * 2 * sector;
#endif
        if (nand->info->col_cycles == 1) {
            /* load and seek to ECC if small block */
            io_write8(NAND_BASE + NAND_CMD, 0x50);
            send_address((int) page, ecc_pos);
            wait_busy();

#if USE_HWECC
            /* read HWECC and fill original ECC register */
            ecc = io_read64(NAND_BASE + NAND_DATA) ^ BCH_NAND_XOR_VAL;
            io_write64(MCUS_BASE + MCUS_NFORGECCL, ecc);
#else
            /* read SECDED ECC */
            for (int i = 0; i < sizeof(ecc_read); i++) {
                ecc_read[i] = io_read8(NAND_BASE + NAND_DATA);
            }
#endif

            /* load and seek to sector data */
            io_write8(NAND_BASE + NAND_CMD, 0x00);
            send_address((int) page, 0);
            wait_busy();
        } else {
            if (sector != 0) {
                /* seek to ECC if large block */
                io_write8(NAND_BASE + NAND_CMD, 0x05);
                send_address(-1, nand->info->page_size + ecc_pos);
                io_write8(NAND_BASE + NAND_CMD, 0xE0);
            }

#if USE_HWECC
            /* read HWECC and fill original ECC register */
            ecc = io_read64(NAND_BASE + NAND_DATA) ^ BCH_NAND_XOR_VAL;
            io_write64(MCUS_BASE + MCUS_NFORGECCL, ecc);
#else
            /* read SECDED ECC */
            for (int i = 0; i < sizeof(ecc_read); i++) {
                ecc_read[i] = io_read8(NAND_BASE + NAND_DATA);
            }
#endif

            /* seek to sector data */
            io_write8(NAND_BASE + NAND_CMD, 0x05);
            send_address(-1, sector * NAND_SECTOR_SIZE);
            io_write8(NAND_BASE + NAND_CMD, 0xE0);
        }

#if USE_FREERTOS
        /* read sector data using DMA */
        io_write32(dma->base + DMA_SRCADDR, NAND_BASE + NAND_DATA);
        io_write32(dma->base + DMA_DSTADDR, (uintptr_t) data + sector * NAND_SECTOR_SIZE);
        io_write16(dma->base + DMA_LENGTH, NAND_SECTOR_SIZE - 1);
        io_write32(dma->base + DMA_MODE, DMA_MODE_RUN | DMA_MODE_INTENB | DMA_MODE_INTPEND |
                 DMA_MODE_DSTIOSIZE32 | DMA_MODE_SRCNOINC | DMA_MODE_SRCIOSIZE32);
        if (xSemaphoreTake(dma_sem, pdMS_TO_TICKS(1000)) == pdFAIL) {
            return false;
        }
        dcache_inv_range((uintptr_t) data + sector * NAND_SECTOR_SIZE, NAND_SECTOR_SIZE);
#else
        /* read sector data using CPU */
        for (int i = 0; i < NAND_SECTOR_SIZE; i += 4) {
            *(uint32_t *) (data + sector * NAND_SECTOR_SIZE + i) = io_read32(NAND_BASE + NAND_DATA);
        }
#endif

#if USE_HWECC
        /* wait for syndrome decoder to finish */
        uint32_t start = timer_get_us();
        while (!((status = io_read32(MCUS_BASE + MCUS_NFECCSTATUS)) & MCUS_NFECCSTATUS_DECDONE)) {
            if (timer_get_us() - start > 10) {
                break;
            }
        }

        /* correct any errors */
        if (status & MCUS_NFECCSTATUS_DECERR) {
            int syn[8], errloc[4];
            uint64_t syndromes = io_read64(MCUS_BASE + MCUS_NFSYNDROME31);
            syn[0] = (int) syndromes & 0x1FFF;
            syn[2] = (int) (syndromes >> 13) & 0x1FFF;
            syn[4] = (int) (syndromes >> 32) & 0x1FFF;
            syn[6] = (int) (syndromes >> 45) & 0x1FFF;
            const int errors = bch_decode_syn(syn, errloc);
            if (errors < 0) {
                return false;
            }
            bch_correct(errors, errloc, data, NULL);
        }
#else
        secded_calculate(data + sector * NAND_SECTOR_SIZE, ecc_calc);
        if (secded_correct(data + sector * NAND_SECTOR_SIZE, ecc_read, ecc_calc) < 0) {
            return false;
        }
        secded_calculate(data + sector * NAND_SECTOR_SIZE + SECDED_BLOCK_SIZE, ecc_calc + ECC_SIZE);
        if (secded_correct(data + sector * NAND_SECTOR_SIZE + SECDED_BLOCK_SIZE, ecc_read + ECC_SIZE, ecc_calc + ECC_SIZE) < 0) {
            return false;
        }
#endif
    }

    return true;
}

bool nand_write_page(uint32_t page, const void *data)
{
    int sectors = nand->info->page_size / NAND_SECTOR_SIZE;
    int block = (int) (page / nand->pages_per_block);
#if !USE_HWECC
    uint8_t ecc_calc[ECC_SIZE * 2];
#endif

    if (nand_block_is_bad(block)) {
        return false;
    }

#if USE_FREERTOS
    dcache_clean_range((uintptr_t) data, nand->info->page_size);
#endif

    if (nand->info->col_cycles == 1) {
        io_write8(NAND_BASE + NAND_CMD, 0x00);
    }
    io_write8(NAND_BASE + NAND_CMD, 0x80);
    send_address((int) page, 0);

    for (int sector = 0; sector < sectors; sector++) {
#if USE_HWECC
        int ecc_pos = nand->info->spare_size / sectors * (sector + 1) - ECC_SIZE;
#else
        int ecc_pos = nand->info->spare_size - ECC_SIZE * 2 * sectors + ECC_SIZE * 2 * sector;
#endif

        if (nand->info->col_cycles > 1 && sector != 0) {
            io_write8(NAND_BASE + NAND_CMD, 0x85);
            send_address(-1, sector * NAND_SECTOR_SIZE);
        }

#if USE_FREERTOS
        /* write data using DMA */
        dcache_clean_range((uintptr_t) data + sector * NAND_SECTOR_SIZE, NAND_SECTOR_SIZE);
        io_write32(dma->base + DMA_SRCADDR, (uintptr_t) data + sector * NAND_SECTOR_SIZE);
        io_write32(dma->base + DMA_DSTADDR, NAND_BASE + NAND_DATA);
        io_write16(dma->base + DMA_LENGTH, NAND_SECTOR_SIZE - 1);
        io_write32(dma->base + DMA_MODE, DMA_MODE_RUN | DMA_MODE_INTENB | DMA_MODE_INTPEND |
                 DMA_MODE_DSTNOINC | DMA_MODE_DSTIOSIZE32 | DMA_MODE_SRCIOSIZE32);
        if (xSemaphoreTake(dma_sem, pdMS_TO_TICKS(1000)) == pdFAIL) {
            return false;
        }
#else
        /* write data using CPU */
        for (int i = 0; i < NAND_SECTOR_SIZE; i += 4) {
            io_write32(NAND_BASE + NAND_DATA, *(uint32_t *) (data + sector * NAND_SECTOR_SIZE + i));
        }
#endif

#if USE_HWECC
        /* wait for ECC encoder to finish and read ECC */
        uint32_t start = timer_get_us();
        while (!(io_read32(MCUS_BASE + MCUS_NFECCSTATUS) & MCUS_NFECCSTATUS_ENCDONE)) {
            if (timer_get_us() - start > 10) {
                break;
            }
        }
        uint64_t ecc = io_read64(MCUS_BASE + MCUS_NFECCL);
#else
        secded_calculate(data + sector * NAND_SECTOR_SIZE, ecc_calc);
        secded_calculate(data + sector * NAND_SECTOR_SIZE + SECDED_BLOCK_SIZE, ecc_calc + ECC_SIZE);
#endif
        if (nand->info->col_cycles == 1) {
            /* increment pointer to ecc_pos */
            for (int col = 0; col < ecc_pos; col += 4) {
                io_write32(NAND_BASE + NAND_DATA, 0xFFFFFFFF);
            }
        } else {
            /* set pointer to ecc_pos */
            io_write8(NAND_BASE + NAND_CMD, 0x85);
            send_address(-1, nand->info->page_size + ecc_pos);
        }

#if USE_HWECC
        /* write out ECC */
        io_write64(NAND_BASE + NAND_DATA, ecc ^ BCH_NAND_XOR_VAL);
#else
        for (int i = 0; i < sizeof(ecc_calc); i++) {
            io_write8(NAND_BASE + NAND_DATA, ecc_calc[i]);
        }
#endif
    }

    /* start program operation */
    io_write8(NAND_BASE + NAND_CMD, 0x10);
    wait_busy();

    return !(nand_status() & NAND_STATUS_FAIL);
}
