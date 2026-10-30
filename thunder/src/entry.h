/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#define WORKING_SIZE 8

#if !defined(__ASSEMBLER__) && !defined(__LINKER__)

#include <stddef.h>
#include <stdint.h>

typedef struct entry_info entry_info_t;
struct entry_info {
    uintptr_t memory_base;
    size_t memory_size;
    uintptr_t working_base;
    uintptr_t working_size;
};

extern entry_info_t entry_info;

#endif
