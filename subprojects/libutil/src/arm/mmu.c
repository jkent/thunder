/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdalign.h>

#include "arm.h"
#include "arm/cache.h"
#include "arm/mmu.h"


#define TT_SECT ((1 << 1) | (1 << 4))
#define TT_NCNB (0 << 2)
#define TT_NCB  (1 << 2)
#define TT_CWT  (2 << 2)
#define TT_CWB  (3 << 2)
#define TT_DOMAIN(n) (n << 5)
#define TT_AP(n) (n << 10)

extern char __binary_start[]; // NOLINT
static uint32_t alignas(16384) ttb[4096];

void mmu_init(void)
{
    bool shadow = ((uintptr_t) __binary_start & 0x80000000) == 0;

    if (shadow) {
        /* MCU-Y */
        for (int i = 0; i < 1024; i++) {
            ttb[i] = (i << 20) |
                    TT_CWB | TT_DOMAIN(0) | TT_AP(3) | TT_SECT;
        }

        /* MCU-S */
        for (int i = 2048; i < 3072; i++) {
            ttb[i] = (i << 20) |
                    TT_NCNB | TT_DOMAIN(0) | TT_AP(3) | TT_SECT;
        }
    } else {
        /* MCU-S */
        for (int i = 0; i < 1024; i++) {
            ttb[i] = (i << 20) |
                    TT_NCNB | TT_DOMAIN(0) | TT_AP(3) | TT_SECT;
        }

        /* MCU-Y */
        for (int i = 2048; i < 3072; i++) {
            ttb[i] = (i << 20) |
                    TT_CWB | TT_DOMAIN(0) | TT_AP(3) | TT_SECT;
        }
    }

    /* Peripherals / I/O space */
    for (int i = 3072; i < 3584; i++) {
        ttb[i] = (i << 20) |
                TT_NCNB | TT_DOMAIN(0) | TT_AP(3) | TT_SECT;
    }

    /* Map ourself to last 1 MiB so high vectors can be used */
    ttb[4095] = ((uintptr_t) __binary_start & 0xfff00000) |
            TT_NCNB | TT_DOMAIN(0) | TT_AP(3) | TT_SECT;

    set_dacr(3);
    set_ttbr((uintptr_t) ttb);
    mmu_enable();
}
