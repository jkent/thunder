/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stddef.h>
#include <stdint.h>


void icache_enable(void);
void icache_disable(void);
void icache_inv_all(void);
void icache_inv_range(uintptr_t addr, size_t len);

void dcache_inv_all(void);
void dcache_clean_all(void);
void dcache_clean_inv_all(void);
void dcache_inv_range(uintptr_t addr, size_t len);
void dcache_clean_range(uintptr_t addr, size_t len);
void dcache_clean_inv_range(uintptr_t addr, size_t len);

void mmu_enable(void);
void mmu_disable(void);
