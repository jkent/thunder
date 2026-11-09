/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#define WORKING_SIZE 8

#if !defined(__ASSEMBLER__) && !defined(__LINKER__)

#include <stddef.h>
#include <stdint.h>

typedef struct boot_info boot_info_t;
struct boot_info {
    uintptr_t memory_base;
    size_t memory_size;
    uintptr_t working_base;
    uintptr_t working_size;
};

extern boot_info_t boot_info;

#endif
