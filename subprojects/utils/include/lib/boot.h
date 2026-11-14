/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#define BOOT_MODE_NAND 0
#define BOOT_MODE_UART 1
#define BOOT_MODE_NOR  2

#define WORKING_SIZE 8

#define DIDJ_MACH_LF1000 0x4D3
#define MACH_LF1000 0x7EC


#if !defined(__ASSEMBLER__) && !defined(__LINKER__)

#include <stddef.h>
#include <stdint.h>


typedef struct boot_info boot_info_t;
struct boot_info {
    uintptr_t memory_base;
    size_t memory_size;
    uintptr_t working_base;
    size_t working_size;
    uint8_t boot_mode;
};

extern boot_info_t boot_info;

#endif
