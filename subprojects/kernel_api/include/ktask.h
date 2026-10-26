/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>

#include "ktypes.h"


/******************************************************************************/
/* Public functions */

extern void ktask_register(ktask_t *task, const ktask_info_t *info);
extern void ktask_unregister(ktask_t *task);
extern void ktask_start(void) __attribute__((noreturn));
extern ktask_t *ktask_current(void);
extern void ktask_yield(void);
extern void ktask_suspend(ktask_t *task);
extern void ktask_resume(ktask_t *task);
extern void ktask_sleep(ktick_t ticks);
extern void ktask_switch(void);