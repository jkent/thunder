/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#define MCUY_BASE (0xC0014800)

#define MCUY_REG(x) (x)

#define MCUY_CFG                        MCUY_REG(0x00)
#define MCUY_TIME0                      MCUY_REG(0x02)
#define MCUY_TIME1                      MCUY_REG(0x04)
#define MCUY_REFRESH                    MCUY_REG(0x08)
#define MCUY_CONTROL                    MCUY_REG(0x0A)
#define MCUY_CLKDELAY                   MCUY_REG(0x0C)
#define MCUY_DQSOUTDELAY                MCUY_REG(0x0E)
#define MCUY_DQSINDELAY                 MCUY_REG(0x10)
