/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <stdio.h>

#include "irq.h"
#include "driver/nand.h"
#include "driver/power.h"
#include "lib/boot.h"
#include "mmu.h"

#if USE_HWECC
#include "lib/bch.h"
#else
#include "lib/secded.h"
#endif

#include "early.h"


static void thunder_boot_nand(void);
static void thunder_boot_nor(void);

void thunder_boot(void)
{
    switch (boot_info.boot_mode) {
    case BOOT_MODE_NAND:
        thunder_boot_nand();
        break;
    case BOOT_MODE_NOR:
        thunder_boot_nor();
        break;
    }
}

static void thunder_boot_nand(void)
{
#if USE_HWECC
    bch_init();
#else
    secded_init();
#endif

    nand_init();
    nand_chip_t *nand = nand_acquire(0, 0);

    uint8_t *data = (uint8_t *) boot_info.memory_base + 0x8000;
    uint8_t *p = data;

    uint32_t length = 0;
    int page = 0;
    while (true) {
        if (!nand_read_page(page + NAND_SECTOR_SIZE * 32 / nand->info->page_size, p)) {
            puts("Error reading NAND");
            power_off();
        }
        if (page++ == 0) {
            length = *(uint32_t *) &data[4] + 4;
        }
        if (p - data >= length) {
            break;
        }
        p += nand->info->page_size;
    }

    uint32_t crc32 = *(uint32_t *) &data[length - 4];
    if (early_crc32(data, length - 4, 0) != crc32) {
        puts("NAND CRC error");
        power_off();
    }

    void (*entrypoint)(uint32_t boot_mode) = (void *) data;
    disable_irqs();
    mmu_disable();
    entrypoint(boot_info.boot_mode);
}

static void thunder_boot_nor(void)
{
    /* TODO */
    puts("NOR boot: TODO");
}
