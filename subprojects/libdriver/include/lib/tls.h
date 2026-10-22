/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stddef.h>
#include <stdint.h>

static inline size_t _tls_size(void)
{
    extern char __tbss_end[];
    extern char __tdata_start[];
    return (size_t)((uintptr_t)__tbss_end - (uintptr_t)__tdata_start);
}

static inline size_t _tls_align(void)
{
    return 8;
}

void _init_tls(void *tls);
void _set_tls(void *tls);
