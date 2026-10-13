/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "lib/macros.h"


#define TIMER0_BASE (0xC0001800)
#define TIMER1_BASE (0xC0001880)
#define TIMER2_BASE (0xC0001900)
#define TIMER3_BASE (0xC0001980)
#define TIMER4_BASE (0xC0001A00)

#define TIMER_REG(x) (x)

#define TIMER_COUNT                     TIMER_REG(0x00)
#define TIMER_MATCH                     TIMER_REG(0x04)
#define TIMER_CONTROL                   TIMER_REG(0x08)
#define TIMER_CONTROL_LDCNT             BIT(6)
#define TIMER_CONTROL_INTPEND           BIT(5)
#define TIMER_CONTROL_INTENB            BIT(4)
#define TIMER_CONTROL_RUN               BIT(3)
#define TIMER_CONTROL_WENB              BIT(2)
#define TIMER_CONTROL_SELTCLK(n)        ((n) << 0)
#define TIMER_CLKENB                    TIMER_REG(0x40)
#define TIMER_CLKENB_TCLKMODE           BIT(3)
#define TIMER_CLKENB_CLKGENENB          BIT(2)
#define TIMER_CLKGEN                    TIMER_REG(0x44)
#define TIMER_CLKGEN_CLKDIV(n)          ((n) << 4)
#define TIMER_CLKGEN_CLKSRCSEL(n)       ((n) << 1)
