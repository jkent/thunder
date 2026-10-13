/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include "lib/asm.S"

    .arm

FUNC _und_handler
    .weak _und_handler
    movs    pc, lr
END_FUNC _und_handler

FUNC _swi_handler
    .weak _swi_handler
    movs    pc, lr
END_FUNC _swi_handler

FUNC _pabort_handler
    .weak _pabort_handler
    subs    pc, lr, #4
END_FUNC _pabort_handler

FUNC _dabort_handler
    .weak _dabort_handler
    subs    pc, lr, #8
END_FUNC _dabort_handler

FUNC _irq_handler
    .weak _irq_handler
    sub     lr, lr, #4
    stmdb   sp!, {r0-r4, lr}
    bl      irq_dispatcher
    ldmia   sp!, {r0-r4, pc}^
END_FUNC _irq_handler

FUNC _fiq_handler
    .weak _fiq_handler
    subs    pc, lr, #4
END_FUNC _fiq_handler
