/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>


/******************************************************************************/
/* Defines */

#define KCRIT_BEGIN() { \
    __attribute__((cleanup(_kcrit_cleanup))) \
    bool _kcrit_status = _kcrit_enter();

#define KCRIT_BREAK() \
    ktask_switch(); \
    _kcrit_exit(_kcrit_status); \
    _kcrit_status = _kcrit_enter();

#define KCRIT_END() \
}


/******************************************************************************/
/* Internal functions */

extern bool _kcrit_enter(void); // NOLINT
extern void _kcrit_exit(bool status); // NOLINT
static inline void _kcrit_cleanup(const bool *status) // NOLINT
{
    _kcrit_exit(*status);
}
