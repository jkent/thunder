/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "ktypes.h"


/******************************************************************************/
/* Internal functions */

/* Try to acuqire a mutex lock, returning true if successful. */
extern bool _kmut_lock(kmut_t *mut); // NOLINT

/* Release a mutex lock, returning true if should yield. */
extern bool _kmut_unlock(kmut_t *mut); // NOLINT
