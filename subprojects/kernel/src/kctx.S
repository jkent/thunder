/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include "arm.h"
#include "lib/asm.S"

#include "kctx_priv.h"


    .arm

FUNC _ktask_ctx_restore
    msr     cpsr_c, #(MODE_SVC | CPSR_I | CPSR_F)
    kctx_restore
END_FUNC _ktask_ctx_restore
