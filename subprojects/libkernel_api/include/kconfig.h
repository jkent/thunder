/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "arm.h"


/******************************************************************************/
/* Defines */

#define KTIMER_TICK_HZ                  1000UL
#define KTASK_IDLE_STACK                0x400UL
#define KTASK_IDLE_HOOK()               wfi()
#define KTASK_PREEMPT                   1UL
#define KTASK_TIME_SLICE                1UL
