/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>


void timer_init(void);
void timer_deinit(void);
uint32_t timer_get_us(void);
void udelay(uint32_t us);
void mdelay(uint32_t ms);
