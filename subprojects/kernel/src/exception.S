/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include "lib/asm.S"
#include "mach/irq.h"
#include "mach/timer.h"

#include "kconfig.h"
#include "kctx.S"


    .arm

FUNC _und_handler
    msr     cpsr_c, #(MODE_UND | CPSR_I | CPSR_F)
    add     lr, lr, #4
    kctx_save

    tst     r2, #CPSR_T
    subeq   r1, r1, #8
    ldreq   r1, [r1]
    subeq   r1, r1, #6
    ldrneh  r1, [r1]

    bl      und_handler
    b       .
END_FUNC _und_handler

FUNC _swi_handler
    msr     cpsr_c, #(MODE_SVC | CPSR_I | CPSR_F)
    add     lr, lr, #4
    kctx_save

    tst     r2, #CPSR_T
    subeq   r1, r1, #8
    ldreq   r1, [r1]
    biceq   r1, r1, #0xff000000
    subne   r1, r1, #6
    ldrneh  r1, [r1]
    andne   r1, r1, #0xff

    bl      swi_handler

    kctx_restore
END_FUNC _swi_handler

FUNC _pabort_handler
    msr     cpsr_c, #(MODE_ABT | CPSR_I | CPSR_F)
    kctx_save
    bl      pabort_handler
    b       .
END_FUNC _pabort_handler

FUNC _dabort_handler
    msr     cpsr_c, #(MODE_ABT | CPSR_I | CPSR_F)
    sub     lr, lr, #4
    kctx_save
    bl      dabort_handler
    b       .
END_FUNC _dabort_handler

FUNC _irq_handler
    msr     cpsr_c, #(MODE_IRQ | CPSR_I | CPSR_F)
    kctx_save

    bl      irq_handler

#if KTASK_PREEMPT
    ldr     r8, =_ktask_yield_request
    ldr     r9, [r8]
    cmp     r9, #0
    beq     1f

    bl      _ktask_switch_impl
#endif

1:  kctx_restore
END_FUNC _irq_handler

FUNC _fiq_handler
    msr     cpsr_c, #(MODE_FIQ | CPSR_I | CPSR_F)
    kctx_save

    bl      _ktimer_handler

#if KTASK_PREEMPT && !KTASK_TIME_SLICE
    ldr     r8, =_ktask_yield_request
    ldr     r9, [r8]
    cmp     r9, #0
    beq     1f
#endif

#if KTASK_PREEMPT || KTASK_TIME_SLICE
    bl      _ktask_switch_impl
#endif

1:  kctx_restore
END_FUNC _fiq_handler
