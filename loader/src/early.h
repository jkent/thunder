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

typedef struct early_data early_data_t;
struct early_data {
    uint32_t memory_base;
    uint32_t memory_size;
    uint8_t boot_mode;
};

extern early_data_t early_data;

uint8_t early_getc(void);
void early_read(void *buf, size_t len);
uint16_t early_get16le(void);
uint32_t early_get32le(void);

void early_putc(uint8_t ch);
void early_write(const void *buf, size_t len);
void early_puts(const char *s);
void early_put32le(uint32_t value);

uint32_t early_crc32(void *buf, size_t len, uint32_t crc);

void nand_boot(void);
void uart_boot(void);
void nor_boot(void);

#endif
