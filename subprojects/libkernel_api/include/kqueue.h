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

/* Initialize a kqueue. */
void kqueue_init(kqueue_t *q, void *buf, size_t item_size, size_t count);

/* Put an item into queue, returning true on success. */
bool kqueue_put(kqueue_t *q, const void *item);

/* Get an item from queue, returning true on success. */
bool kqueue_get(kqueue_t *q, void *item, ktick_t ticks);
