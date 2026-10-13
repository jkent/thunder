/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include "arm.h"
#include "lib/asm.S"


    .text
    .arm

FUNC vectors, .vectors, 32
    b       _start
    b       _und_handler
    b       _swi_handler
    b       _pabort_handler
    b       _dabort_handler
    b       _start
    b       _irq_handler
    b       _fiq_handler
END_FUNC vectors

FUNC _start
    /* initaliaze sctlr */
    mov     r0, #0x00050000
    mcr     p15, 0, r0, c1, c0, 0 // sctlr

    /* setup stacks */
    msr     cpsr_c, #(MODE_IRQ | CPSR_I | CPSR_F)
    ldr     sp, =__stack
    msr     cpsr_c, #(MODE_FIQ | CPSR_I | CPSR_F)
    ldr     sp, =__stack - 0x2000
    msr     cpsr_c, #(MODE_ABT | CPSR_I | CPSR_F)
    ldr     sp, =__stack - 0x4000
    msr     cpsr_c, #(MODE_UND | CPSR_I | CPSR_F)
    ldr     sp, =__stack - 0x6000
    msr     cpsr_c, #(MODE_SVC | CPSR_I | CPSR_F)
    ldr     sp, =__stack - 0x8000

    /* zero .bss, requires 8-byte alignment */
    ldr     r0, =__bss_start
    ldr     r1, =__bss_end
    mov     r2, #0
    mov     r3, #0
1:  cmp     r0, r1
    bge     2f
    stmia   r0!, {r2, r3}
    b       1b
2:

    ldr     r0, =icache_enable
    blx     r0

    /* clear fault registers */
    mov     r0, #0
    mcr     p15, 0, r0, c5, c0, 0 // dfsr
    mcr     p15, 0, r0, c5, c0, 1 // ifsr
    mcr     p15, 0, r0, c6, c0, 0 // dfar

    /* call constructors */
    ldr     r4, =__init_array_start
    ldr     r5, =__init_array_end
1:  cmp     r4, r5
    bge     2f
    ldr     r0, [r4], #4
    blx     r0
    b       1b
2:

    bl      _init
    mov     r0, #0
    mov     r1, #0
    bl      main
    b       .
END_FUNC _start
