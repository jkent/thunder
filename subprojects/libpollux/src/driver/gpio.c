/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "driver/gpio.h"
#include "driver/irq.h"
#include "lib/io.h"
#include "lib/macros.h"
#include "mach/alive.h"
#include "mach/gpio.h"


static gpio_irq_handler_t gpio_irq_handlers[96];

static void gpio_irq_handler(void *arg)
{
    (void) arg;

    uintptr_t base = GPIOA_BASE;
    for (int i = 0; i < 3; i++) {
        uint32_t det = io_read32(base + GPIO_INTENB) & io_read32(base + GPIO_DET);
        for (int j = 0; j < 32; j++) {
            if (det & BIT(j)) {
                if (gpio_irq_handlers[32 * i + j]) {
                    gpio_irq_handlers[32 * i + j](32 * i + j);
                }
                io_write32(base + GPIO_DET, BIT(j));
            }
        }
        base += 0x40;
    }
}

void gpio_init(void)
{
    irq_register(IRQN_GPIO, gpio_irq_handler, NULL);
    irq_enable(IRQN_GPIO);
}

void gpio_set_function(uint8_t gpio, enum gpio_fn fn)
{
    if (gpio >= 96) {
        return;
    }
    uintptr_t base = GPIOA_BASE + ((gpio >> 5) * 0x40);
    uintptr_t altfn = gpio & BIT(4) ? GPIO_ALTFNH : GPIO_ALTFNL;;
    uint8_t gpio32 = gpio & 0x1F;
    uint8_t gpio16 = gpio & 0xF;

    switch (fn) {
    case GPIO_FN_INPUT:
    case GPIO_FN_OUTPUT:
        io_clrsetbits32(base + GPIO_OUTENB, fn == GPIO_FN_INPUT ? BIT(gpio32) : 0,
                fn == GPIO_FN_OUTPUT ? BIT(gpio32) : 0);
        io_clrsetbits32(base + altfn, GPIO_ALTFN_MASK << (gpio16 * 2), GPIO_ALTFN_GPIO << (gpio16 * 2));
        break;
    case GPIO_FN_ALT1:
        io_clrsetbits32(base + altfn, GPIO_ALTFN_MASK << (gpio16 * 2), GPIO_ALTFN_ALTFN1 << (gpio16 * 2));
        break;
    case GPIO_FN_ALT2:
        io_clrsetbits32(base + altfn, GPIO_ALTFN_MASK << (gpio16 * 2), GPIO_ALTFN_ALTFN2 << (gpio16 * 2));
        break;
    }
}

bool gpio_get_level(uint8_t gpio)
{
    uint8_t gpio32 = gpio & 0x1F;

    if ((gpio & 0xE0) == GPIOALIVE) {
        return !!(io_read32(ALIVE_BASE + ALIVE_GPIOREADREG) & BIT(gpio32));
    }

    if (gpio >= 96) {
        return false;
    }
    uintptr_t base = GPIOA_BASE + ((gpio >> 5) * 0x40);
    return !!(io_read32(base + GPIO_PAD) & BIT(gpio32));
}

void gpio_set_level(uint8_t gpio, bool level)
{
    uintptr_t base;
    uint8_t gpio32 = gpio & 0x1F;

    switch (gpio & 0xE0) {
    case GPIOA:
    case GPIOB:
    case GPIOC:
        base = GPIOA_BASE + ((gpio >> 5) * 0x40);
        break;
    case GPIOALIVE:
        io_write32(ALIVE_BASE + ALIVE_PWRGATEREG, ALIVE_PWRGATEREG_NPOWERGATING);
        if (level) {
            io_write32(ALIVE_BASE + ALIVE_GPIORSTREG, 0);
            io_write32(ALIVE_BASE + ALIVE_GPIOSETREG, BIT(gpio32));
        } else {
            io_write32(ALIVE_BASE + ALIVE_GPIOSETREG, 0);
            io_write32(ALIVE_BASE + ALIVE_GPIORSTREG, BIT(gpio32));
        }
        io_write32(ALIVE_BASE + ALIVE_PWRGATEREG, 0);
        return;
    default:
        return;
    }

    io_clrsetbits32(base + GPIO_OUT, !level ? BIT(gpio32) : 0, level ? BIT(gpio32) : 0);
}

void gpio_register_irq(uint8_t gpio, gpio_irq_handler_t handler)
{
    if (gpio >= 96) {
        return;
    }

    uintptr_t base = GPIOA_BASE + ((gpio >> 5) * 0x40);
    uint8_t gpio32 = gpio & 0x1F;
    gpio_irq_handlers[gpio] = handler;
    io_clrsetbits32(base + GPIO_INTENB, !handler ? BIT(gpio32) : 0, handler ? BIT(gpio32) : 0);
}

void gpio_set_irq_mode(uint8_t gpio, enum gpio_irq_mode mode)
{
    if (gpio >= 96) {
        return;
    }

    uintptr_t base = GPIOA_BASE + ((gpio >> 5) * 0x40);;
    uintptr_t detmode = gpio & BIT(4) ? GPIO_DETMODEH : GPIO_DETMODEL;;
    io_clrsetbits32(base + detmode, GPIO_DET_MASK, mode);
}

enum gpio_irq_mode gpio_get_irq_mode(uint8_t gpio)
{
    if (gpio >= 96) {
        return GPIO_IRQ_LOW;
    }

    uintptr_t base = GPIOA_BASE + ((gpio >> 5) * 0x40);
    uintptr_t detmode = gpio & BIT(4) ? GPIO_DETMODEH : GPIO_DETMODEL;;
    uint8_t gpio16 = gpio & 0xF;
    return (io_read32(base + detmode) >> (gpio16 * 2)) & 0x3;
}
