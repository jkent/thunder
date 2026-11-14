/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>


#define GPIOA       0
#define GPIOB       32
#define GPIOC       64
#define GPIOALIVE   128

enum gpio_fn {
    GPIO_FN_INPUT,
    GPIO_FN_OUTPUT,
    GPIO_FN_ALT1,
    GPIO_FN_ALT2,
};

enum gpio_irq_mode {
    GPIO_IRQ_LOW,
    GPIO_IRQ_HIGH,
    GPIO_IRQ_FALL,
    GPIO_IRQ_RISE,
};

typedef void (*gpio_irq_handler_t)(uint8_t gpio);

void gpio_init(void);
void gpio_set_function(uint8_t gpio, enum gpio_fn fn);
uint32_t gpio_get_port(uint8_t port);
bool gpio_get_level(uint8_t gpio);
void gpio_set_level(uint8_t gpio, bool level);
void gpio_register_irq(uint8_t gpio, gpio_irq_handler_t handler);
void gpio_set_irq_mode(uint8_t gpio, enum gpio_irq_mode mode);
enum gpio_irq_mode gpio_get_irq_mode(uint8_t gpio);
uint32_t gpio_get_scratch(void);
void gpio_set_scratch(uint32_t value);
