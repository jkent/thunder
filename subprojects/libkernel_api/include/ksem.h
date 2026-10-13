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

/* Give to semaphore from an interrupt. */
extern void ksem_give_isr(ksem_t *sem);

/* Give to a semaphore. */
extern void ksem_give(ksem_t *sem);

/* Take from a semaphore with a timeout, returning true if successful. */
extern bool ksem_take(ksem_t *sem, ktick_t ticks);
