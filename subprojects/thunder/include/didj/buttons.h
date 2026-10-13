/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdint.h>

#include "../../subprojects/libpollux/include/driver/gpio.h"


#define BTN_L (GPIOC | 0)
#define BTN_R (GPIOC | 1)
#define BTN_U (GPIOC | 2)
#define BTN_D (GPIOC | 3)
#define BTN_L1 (GPIOC | 4)
#define BTN_R1 (GPIOC | 7)
#define BTN_A (GPIOC | 8)
#define BTN_B (GPIOC | 9)
#define BTN_HOME (GPIOC | 10)
#define BTN_HINT (GPIOC | 12)
#define BTN_BRIGHTNESS (GPIOC | 13)
#define BTN_POWER (GPIOC | 20)

void buttons_init(void);
uint32_t buttons_read(void);
