/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdint.h>


#define BUTTON_INITIAL_MS 300
#define BUTTON_INTERVAL_MS 50

typedef enum button_state button_state_t;
enum button_state {
    BUTTON_UNPRESSED,
    BUTTON_PRESSED,
    BUTTON_REPEAT,
};

typedef struct button_data button_data_t;
struct button_data {
    button_state_t state;
    uint32_t time;
};

void buttons_init(void);
uint32_t btn_debounce(uint32_t sample);
bool btn_oneshot(button_data_t *btn, uint32_t now, bool state);
bool btn_repeat(button_data_t *btn, uint32_t now, bool state);
