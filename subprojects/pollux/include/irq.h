/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <assert.h>
#include <stdbool.h>

#include "arm.h"
#include "mach/irq.h"


typedef void (*irq_handler_t)(void *arg);
extern bool _irq_context;

void irq_init(void);
void irq_enable(int num);
int irq_disable(int num);
void irq_set_fiq(int num, bool fiq);
void irq_register(int irq, irq_handler_t handler_fn, void *arg);
void irq_dispatcher(void);

static inline void _irq_critical_cleanup(const int *irqn)
{
    if (*irqn >= 0) {
        irq_enable(*irqn);
    }
}

#define IRQN_CRITICAL_BEGIN(irqn) { \
    int _irq_disabled = irqn; \
    __attribute__((cleanup(_irq_critical_cleanup))) \
    int _irqn_enable = irq_disable(irqn);

#define IRQN_CRITICAL_END(irqn) \
    (void) _irq_disabled; \
    assert(_irq_disabled == irqn); \
}

#define enable_irqs() cpsr_clear(CPSR_I | CPSR_F)
#define disable_irqs() cpsr_set(CPSR_I | CPSR_F)
