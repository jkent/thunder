/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#ifndef __ASSEMBLER__

#include <stdint.h>

#include "ktypes.h"


void swi_handler(const kctx_t *ctx, const int swi);

#else

    .macro kctx_save
    /* save lr */
    push    {lr}

    /* get current context */
    ldr     lr, =_ktask_active
    ldr     lr, [lr]

    /* save task r0-r14 registers into task ctx */
    add     lr, lr, #8
    stm     lr, {r0-r14}^
    nop
    sub     r0, lr, #8

    /* save critical nesting and spsr in task ctx */
    ldr     r1, =_kcrit_nesting
    ldr     r1, [r1]
    mrs     r2, spsr
    stm     r0, {r1, r2}
    add     lr, r0, #68

    /* save exception lr as pc in task ctx */
    pop     {r1}
    str     r1, [lr]
    .endm

    .macro kctx_restore
    ldr     lr, =_ktask_active
    ldr     lr, [lr]

    /* load critical nesting and spsr from task ctx */
    ldm     lr!, {r1, r2}
    ldr     r0, =_kcrit_nesting
    str     r1, [r0]
    msr     spsr, r2

    /* restore all system mode registers */
    ldm     lr, {r0-r14}^
    nop

    ldr     lr, [lr, #60]
    subs    pc, lr, #4
    .endm

#endif
