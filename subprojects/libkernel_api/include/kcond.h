/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "ktypes.h"


/******************************************************************************/
/* Public functions */

/* Wakes up all tasks waiting on a condition variable. */
extern void kcond_broadcast(kcond_t *cond);

/* Wakes up a single task waiting on a condition variable. */
extern void kcond_signal(kcond_t *cond);

/* Wait on a condition variable with a timeout, returns true if successful. */
extern bool kcond_wait(kcond_t *cond, kmut_t *mut, ktick_t ticks);
