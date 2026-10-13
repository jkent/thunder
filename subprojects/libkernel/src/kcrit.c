/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <assert.h>
#include <stdint.h>

#include "arm.h"
#include "driver/irq.h"

#include "kcrit.h"
#include "ktask.h"
#include "ktask_priv.h"
#include "ktypes.h"


uint32_t _kcrit_nesting; // NOLINT

bool _kcrit_enter(void)
{
    bool status = false;

    status = !(get_cpsr() & (CPSR_I | CPSR_F));
    disable_irqs();
    _kcrit_nesting++;

    return status;
}

void _kcrit_exit(const bool status)
{
    assert(_kcrit_nesting > 0U);

    if (_kcrit_nesting > 0U) {
        _kcrit_nesting--;
        if (_kcrit_nesting == 0U) {
            if (status) {
                enable_irqs();
                if (_ktask_yield_request && !_irq_context) {
                    __asm__ __volatile__ ("swi #0" ::: "memory");
                }
            }
        }
    }
}
