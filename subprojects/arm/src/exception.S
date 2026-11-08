/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include "arm.h"
#include "asm.S"

    .arm

FUNC exception_setup
    mrc     p15, 0, r0, c1, c0, 0 // sctlr
    orr     r0, r0, #SCTLR_V
    mcr     p15, 0, r0, c1, c0, 0 // sctlr

1:  mrc     p15, 0, r15, c7, c10, 3 // clean dcache
    bne     1b

    mcr     p15, 0, r0, c7, c10, 4 // drain write buffer
    mcr     p15, 0, r0, c7, c5, 0 // invalidate icache

    msr     cpsr, #(MODE_FIQ | CPSR_I | CPSR_F)
    ldr     sp, =__stack
    msr     cpsr, #(MODE_IRQ | CPSR_I | CPSR_F)
    ldr     sp, =__stack - 0x2000
    msr     cpsr, #(MODE_ABT | CPSR_I | CPSR_F)
    ldr     sp, =__stack - 0x4000
    msr     cpsr, #(MODE_UND | CPSR_I | CPSR_F)
    ldr     sp, =__stack - 0x6000
    msr     cpsr, #(MODE_SVC | CPSR_I | CPSR_F)

    bx      lr
END_FUNC exception_setup

FUNC default_und_handler
    ldr     r0, =1f
    bl      puts
    b       .
1:
    .asciz "Undefined instruction"
END_FUNC default_und_handler

FUNC default_swi_handler
    ldr     r0, =1f
    bl      puts
    b       .
1:
    .asciz "SWI"
END_FUNC default_swi_handler

FUNC default_pabort_handler
    ldr     r0, =1f
    bl      puts
    b       .
1:
    .asciz "Prefetch abort"
END_FUNC default_pabort_handler

FUNC default_dabort_handler
    ldr     r0, =1f
    bl      puts
    b       .
1:
    .asciz "Data abort"
END_FUNC default_dabort_handler

FUNC default_irq_handler
    sub     lr, #4
    stmdb   sp!, {r0-r4, lr}
    bl      irq_dispatcher
    ldmia   sp!, {r0-r4, pc}^
END_FUNC default_irq_handler

FUNC default_fiq_handler
    ldr     r0, =1f
    bl      puts
    b       .
1:
    .asciz "FIQ"
END_FUNC default_fiq_handler
