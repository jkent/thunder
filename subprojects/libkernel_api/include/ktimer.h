/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdint.h>

#include "ktypes.h"


/******************************************************************************/
/* Public functions */

/* Returns the current tick counter value. */
ktick_t ktimer_now(void);

/* Registers and starts a timer with the given parameters. */
extern void ktimer_start(ktimer_t *timer, ktick_t ticks, bool periodic,
                         ktimer_cb_t cb, void *user);

/* Stops and unregisters a timer. */
extern void ktimer_stop(ktimer_t *timer);
