/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>

#include "mach/irq.h"


#define IRQN_SYSTIMER IRQN_TIMER0

void systimer_init(int hz);
void systimer_clear(void);
