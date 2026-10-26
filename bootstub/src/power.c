/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <stdint.h>

#include "lib/io.h"
#include "mach/alive.h"

#include "power.h"


static bool power_button_poll(void)
{
    return !!(io_read32(ALIVE_BASE + ALIVE_GPIOREAD) & ALIVE_GPIO_VDDPWRTOGGLE);
}

void power_task(void)
{
    static bool power_button_released;
    static uint8_t power_button_debounce;

    if (!power_button_released) {
        if (!power_button_poll()) {
            if (++power_button_debounce >= 10) {
                power_button_released = true;
                power_button_debounce = 0;
            }
        } else {
            power_button_debounce = 0;
        }
    } else {
        if (power_button_poll()) {
            if (++power_button_debounce >= 10) {
                power_off();
            }
        } else {
            power_button_debounce = 0;
        }
    }
}

void power_off(void)
{
    io_write32(ALIVE_BASE + ALIVE_PWRGATE, ALIVE_PWRGATE_NPOWERGATING);
    io_write32(ALIVE_BASE + ALIVE_GPIOSET, 0);
    io_write32(ALIVE_BASE + ALIVE_GPIORST, ALIVE_GPIO_VDDPWRON);
    io_write32(ALIVE_BASE + ALIVE_PWRGATE, 0);

    while (true)
        ;
}
