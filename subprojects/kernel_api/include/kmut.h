/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "ktypes.h"


/******************************************************************************/
/* Public functions */

/* Acuqire a mutex lock with a timeout, returning true if successful. */
extern bool kmut_lock(kmut_t *mut, ktick_t ticks);

/* Release a mutex lock. */
extern void kmut_unlock(kmut_t *mut);
