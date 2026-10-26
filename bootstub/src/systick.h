/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include "arm/irq.h"
#include "mach/timer.h"


#define IRQN_SYSTIMER IRQN_TIMER0
#define SYSTICK_BASE TIMER0_BASE

void systick_init(void);
