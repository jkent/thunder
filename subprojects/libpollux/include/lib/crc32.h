/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdint.h>


void crc32_table_init(void);
uint32_t crc32_init(void);
uint32_t crc32_update(uint32_t crc, uint8_t byte);
uint32_t crc32_finalize(uint32_t crc);
