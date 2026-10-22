/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include "driver/gpio.h"
#include "driver/power.h"
#include "driver/timer.h"


enum power_state {
    POWER_STATE_INIT,
    POWER_STATE_IDLE,
    POWER_STATE_SHUTDOWN,
};

void power_off(void)
{
    gpio_set_level(GPIOALIVE | 7, false);
}

void power_poll(uint32_t now)
{
    static enum power_state state = POWER_STATE_INIT;
    static uint32_t start;

    switch (state) {
    case POWER_STATE_INIT:
        if (!gpio_get_level(GPIOALIVE + 8)) {
            if (now - start > 500000) {
                state = POWER_STATE_IDLE;
            }
        } else {
            start = now;
        }
        break;

    case POWER_STATE_IDLE:
        if (gpio_get_level(GPIOALIVE + 8)) {
            state = POWER_STATE_SHUTDOWN;
        }
        break;

    case POWER_STATE_SHUTDOWN:
        if (gpio_get_level(GPIOALIVE + 8)) {
            start = now;
        } else if (now - start > 100000) {
            power_off();
        }
        break;
    }
}
