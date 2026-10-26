/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdint.h>

#include "ktypes.h"


/******************************************************************************/
/* Internal variables */

extern volatile ktick_t _ktimer_now; // NOLINT

/******************************************************************************/
/* Internal functions */

extern void _ktimer_init(void); // NOLINT
extern void _ktimer_handler(void *arg); // NOLINT
