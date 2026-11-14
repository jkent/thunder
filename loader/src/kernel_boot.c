/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <endian.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cache.h"
#include "irq.h"
#include "driver/nand.h"
#include "driver/power.h"
#include "lib/boot.h"
#include "mmu.h"
#include "lib/atags.h"

#if USE_HWECC
#include "lib/bch.h"
#else
#include "lib/secded.h"
#endif

#include "early.h"
#include "tfs.h"


#define KERNEL0_ADDR 0x200000
#define KERNEL0_SIZE 0x200000
#define KERNEL1_ADDR 0x1200000
#define KERNEL1_SIZE 0x200000

void kernel_boot(void)
{
    uintptr_t loadaddr = 0x8000;

#if USE_HWECC
    bch_init();
#else
    secded_init();
#endif
    nand_init();

    if (tfs_load(0, KERNEL0_ADDR, KERNEL0_SIZE,"uImage", (void *) loadaddr - 64)) {
        goto boot;
    }
    if (tfs_load(0, KERNEL1_ADDR, KERNEL1_SIZE,"uImage", (void *) loadaddr - 64)) {
        goto boot;
    }
    return;

boot:
    char *cmdline = "mem=18M init=/sbin/init console=ttyS0,115200 root=31:04 ro rootflags=noatime rootfstype=jffs2 ubi.mtd=Brio ubi.mtd=prg_Brio ubi.mtd=Cartridge ubi.mtd=EXT ubi.mtd=prg_EXT";
    void *atags = build_atags(cmdline, strlen(cmdline));
    void (*entrypoint)(uint32_t r0, uint32_t mach_id, void *atags) = (void *) loadaddr;
    disable_irqs();
    mmu_disable();
    icache_disable();
    entrypoint(0, DIDJ_MACH_LF1000, atags);
}
