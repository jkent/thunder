/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include "arm.h"
#include "lib/asm.S"


    .text
    .arm

FUNC _start
    /* initalize sctlr */
    mov     r0, #0x00050000
    mcr     p15, 0, r0, c1, c0, 0 // sctlr

    /* setup SVC stack, lower 64K */
    msr     cpsr, #(MODE_SVC | CPSR_I | CPSR_F)
    ldr     sp, =__stack - 0x10000

    /* relocate, requires 8-byte alignment */
    mov     r0, #0
    ldr     r1, =__init_start
    mov     r2, #0x4000
    add     r2, r1, r2
    cmp     r0, r1
    bge     2f
1:  ldmia   r0!, {r3, r4}
    stmia   r1!, {r3, r4}
    cmp     r1, r2
    blo     1b
2:

    /* jump to relocation */
    ldr     r0, =1f + 1
    bx      r0

    .thumb

    /* zero .bss, requires 8-byte alignment */
1:  ldr     r0, =__bss_start
    ldr     r1, =__bss_end
    mov     r2, #0
    mov     r3, #0
1:  cmp     r0, r1
    bge     2f
    stmia   r0!, {r2, r3}
    b       1b

2:  bl      _early
    bl      _init
    mov     r0, #0
    mov     r1, #0
    bl      main
    b       .
END_FUNC _start
