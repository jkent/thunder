/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include "didj/buttons.h"
#include "driver/gpio.h"
#include "lib/io.h"
#include "mach/gpio.h"


void buttons_init(void)
{
    gpio_set_function(BTN_L, GPIO_FN_INPUT);
    gpio_set_function(BTN_R, GPIO_FN_INPUT);
    gpio_set_function(BTN_U, GPIO_FN_INPUT);
    gpio_set_function(BTN_D, GPIO_FN_INPUT);
    gpio_set_function(BTN_L1, GPIO_FN_INPUT);
    gpio_set_function(BTN_R1, GPIO_FN_INPUT);
    gpio_set_function(BTN_A, GPIO_FN_INPUT);
    gpio_set_function(BTN_B, GPIO_FN_INPUT);
    gpio_set_function(BTN_HOME, GPIO_FN_INPUT);
    gpio_set_function(BTN_HINT, GPIO_FN_INPUT);
    gpio_set_function(BTN_PAUSE, GPIO_FN_INPUT);
    gpio_set_function(BTN_BRIGHTNESS, GPIO_FN_INPUT);
    gpio_set_function(BTN_POWER, GPIO_FN_INPUT);
}

uint32_t buttons_read(void)
{
    return io_read32(GPIOC_BASE + GPIO_PAD);
}
