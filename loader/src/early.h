/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stddef.h>
#include <stdint.h>


uint8_t early_getc(void);
void early_read(void *buf, size_t len);
uint16_t early_get16le(void);
uint32_t early_get32le(void);

void early_putc(uint8_t ch);
void early_write(const void *buf, size_t len);
void early_puts(const char *s);
void early_put32le(uint32_t value);

uint32_t early_crc32(void *buf, size_t len, uint32_t crc);
