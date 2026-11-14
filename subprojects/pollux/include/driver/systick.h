/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>

#include "mach/irq.h"
#include "mach/timer.h"


#define SYSTICK_BASE TIMER0_BASE
#define IRQN_SYSTICK IRQN_TIMER0

void systick_init(int hz);
void systick_deinit(void);
void systick_register_irq(void);
void systick_clear(void);
void systick_handler(void *user);
