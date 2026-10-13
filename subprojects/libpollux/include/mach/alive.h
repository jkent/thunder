/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "lib/macros.h"


#define ALIVE_BASE (0xC0019000)

#define ALIVE_REG(x) (x)

#define ALIVE_PWRGATEREG                ALIVE_REG(0x00)
    #define ALIVE_PWRGATEREG_NPOWERGATING BIT(0)
#define ALIVE_GPIORSTREG                ALIVE_REG(0x04)
#define ALIVE_GPIOSETREG                ALIVE_REG(0x08)
#define ALIVE_GPIOREADREG               ALIVE_REG(0x0C)
    #define ALIVE_GPIO_VDDPWRTOGGLE     BIT(8)
    #define ALIVE_GPIO_VDDPWRONRST      BIT(7)
    #define ALIVE_GPIO(n)               BIT(n)
#define ALIVE_GPIOSCRATCHRST            ALIVE_REG(0x10)
#define ALIVE_GPIOSCRATCHSET            ALIVE_REG(0x14)
#define ALIVE_GPIOSCRATCREAD            ALIVE_REG(0x18)
