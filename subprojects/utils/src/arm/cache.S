/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include "arm.h"
#include "lib/asm.S"


    .syntax unified
    .arm

FUNC icache_enable
    // drain write buffer
    mcr     p15, 0, r0, c7, c10, 4

    // invalidate icache
    mcr     p15, 0, r0, c7, c5, 0

    // enable icache
    mrc     p15, 0, r0, c1, c0, 0 // sctlr
    orr     r0, r0, #SCTLR_I
    mcr     p15, 0, r0, c1, c0, 0 // sctlr

    bx      lr
END_FUNC icache_enable

FUNC icache_disable
    mrc     p15, 0, r0, c1, c0, 0 // sctlr
    bic     r0, r0, #SCTLR_I
    mcr     p15, 0, r0, c1, c0, 0 // sctlr

    bx      lr
END_FUNC icache_disable

FUNC icache_inv_all
    mcr     p15, 0, r0, c7, c5, 0
    mcr     p15, 0, r0, c7, c10, 4
    nop
    nop
    nop
    bx      lr
END_FUNC icache_inv_all

FUNC icache_inv_range
    add     r1, r0, r1
    bic     r0, r0, #0x1F
1:  mcr     p15, 0, r0, c7, c5, 1
    add     r0, r0, #0x20
    cmp     r0, r1
    blo     1b
    bx      lr
END_FUNC icache_inv_range


FUNC dcache_inv_all
    mcr     p15, 0, r0, c7, c6, 0
    mcr     p15, 0, r0, c7, c10, 4
    bx      lr
END_FUNC dcache_inv_all

FUNC dcache_clean_all
    mrc     p15, 0, r15, c7, c10, 3
    bne     dcache_clean_all
    mcr     p15, 0, r0, c7, c10, 4 // DSB
    bx      lr
END_FUNC dcache_clean_all

FUNC dcache_clean_inv_all
    mrc     p15, 0, r15, c7, c14, 3
    bne     dcache_clean_inv_all
    mcr     p15, 0, r0, c7, c10, 4 // DSB
    bx      lr
END_FUNC dcache_clean_inv_all

FUNC dcache_inv_range
    add     r1, r0, r1
    bic     r0, r0, #0x1F
1:  mcr     p15, 0, r0, c7, c6, 1
    add     r0, r0, #0x20
    cmp     r0, r1
    blo     1b
    mcr     p15, 0, r0, c7, c10, 4 // DSB
    bx      lr
END_FUNC dcache_inv_range

FUNC dcache_clean_range
    add     r1, r0, r1
    bic     r0, r0, #0x1F
1:  mcr     p15, 0, r0, c7, c10, 1
    add     r0, r0, #0x20
    cmp     r0, r1
    blo     1b
    mcr     p15, 0, r0, c7, c10, 4 // DSB
    bx      lr
END_FUNC dcache_clean_range

FUNC dcache_clean_inv_range
    add     r1, r0, r1
    bic     r0, r0, #0x1F
1:  mcr     p15, 0, r0, c7, c14, 1
    add     r0, r0, #0x20
    cmp     r0, r1
    blo     1b
    mcr     p15, 0, r0, c7, c10, 4 // DSB
    bx      lr
END_FUNC dcache_clean_inv_range

FUNC mmu_enable
    // invalidate dcache
    mcr     p15, 0, r0, c7, c6, 0
    // invalidate tlb
    mcr     p15, 0, r0, c8, c7, 0

    mrc     p15, 0, r0, c1, c0, 0 // sctlr
    orr     r0, r0, #(SCTLR_C | SCTLR_M)
    mcr     p15, 0, r0, c1, c0, 0 // sctlr

    nop
    nop
    nop
    bx      lr
END_FUNC mmu_enable

FUNC mmu_disable
    // clean and invalidate dcache
    mrc     p15, 0, r15, c7, c14, 3
    bne     mmu_disable
    mcr     p15, 0, r0, c7, c10, 4 // DSB

    mrc     p15, 0, r0, c1, c0, 0 // sctlr
    bic     r0, r0, #(SCTLR_C | SCTLR_M)
    mcr     p15, 0, r0, c1, c0, 0 // sctlr

    nop
    nop
    nop
    bx      lr
END_FUNC mmu_disable
