/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "driver/gpio.h"
#include "lib/btn.h"
#include "lib/io.h"
#include "mach/gpio.h"


uint32_t btn_debounce(uint32_t sample)
{
    static uint32_t cnt0, cnt1;
    static uint32_t state = 0xFFFFFFFF;
    uint32_t delta = sample ^ state;
    cnt1 = (cnt1 ^ cnt0) & (delta & sample);
    cnt0 = ~cnt0 & (delta & sample);
    state ^= (delta & ~(cnt0 | cnt1));
    return ~state;
}

bool btn_oneshot(button_data_t *btn, uint32_t now, bool state)
{
    switch (btn->state) {
    case BUTTON_UNPRESSED:
        if (state) {
            btn->state = BUTTON_PRESSED;
            return true;
        }
        break;

    default:
    case BUTTON_PRESSED:
        if (!state) {
            btn->state = BUTTON_UNPRESSED;
        }
        break;
    }
    return false;
}

bool btn_repeat(button_data_t *btn, uint32_t now, bool state)
{
    switch (btn->state) {
    case BUTTON_UNPRESSED:
        if (state) {
            btn->state = BUTTON_PRESSED;
            btn->time = now;
            return true;
        }
        break;

    case BUTTON_PRESSED:
        if (!state) {
            btn->state = BUTTON_UNPRESSED;
        } else if (now - btn->time > BUTTON_INITIAL_MS * 1000) {
            btn->state = BUTTON_REPEAT;
            btn->time += BUTTON_INITIAL_MS * 1000;
            return true;
        }
        break;

    case BUTTON_REPEAT:
        if (!state) {
            btn->state = BUTTON_UNPRESSED;
        } else if (now - btn->time > BUTTON_INTERVAL_MS * 1000) {
            btn->time += BUTTON_INTERVAL_MS * 1000;
            return true;
        }
    }

    return false;
}
