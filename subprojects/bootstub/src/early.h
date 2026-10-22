/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#define BOOT_MODE_NAND 0
#define BOOT_MODE_UART 1
#define BOOT_MODE_NOR  2

#if !defined(__ASSEMBLER__) && !defined(__LINKER__)

#include <stddef.h>
#include <stdint.h>


uint8_t early_getc(void);
void early_putc(uint8_t ch);
void early_puts(void *s);
uint32_t early_crc32(void *buf, size_t len, uint32_t crc);

#endif