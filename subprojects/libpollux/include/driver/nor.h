/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


void nor_init(void);
size_t nor_chip_size(int num);
void nor_read(int num, void *buf, uintptr_t addr, size_t len);
bool nor_write(int num, const void *buf, uintptr_t addr, size_t len);
bool nor_sector_erase(int num, uintptr_t addr);
bool nor_chip_erase(int num);
