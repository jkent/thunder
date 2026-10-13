/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include "arm.h"
#include "lib/asm.S"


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

WEAK_FUNC _und_handler
    ldr     r0, =1f
    bl      puts
    b       .
1:
    .asciz "Undefined instruction"
END_FUNC _und_handler

WEAK_FUNC _swi_handler
    ldr     r0, =1f
    bl      puts
    b       .
1:
    .asciz "SWI"
END_FUNC _swi_handler

WEAK_FUNC _pabort_handler
    ldr     r0, =1f
    bl      puts
    b       .
1:
    .asciz "Prefetch abort"
END_FUNC _pabort_handler

WEAK_FUNC _dabort_handler
    ldr     r0, =1f
    bl      puts
    b       .
1:
    .asciz "Data abort"
END_FUNC _dabort_handler

WEAK_FUNC _irq_handler
    push    {r0-r4, lr}
    bl      irq_dispatcher
    pop     {r0-r4, lr}
    subs    pc, lr, #4
END_FUNC _irq_handler

WEAK_FUNC _fiq_handler
    ldr     r0, =1f
    bl      puts
    b       .
1:
    .asciz "FIQ"
END_FUNC _fiq_handler
