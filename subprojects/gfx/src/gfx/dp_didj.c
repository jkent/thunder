/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

/* This is a driver for ili9322 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "driver/timer.h"
#include "driver/spi.h"
#include "gfx/dp.h"
#include "io.h"
#include "mach/alive.h"
#include "mach/dpc.h"
#include "mach/gpio.h"
#include "macros.h"


#define CHIPID              0x96

#define REG_CHIPID          0x00
#define REG_AMPLITUDE       0x01
#define REG_HIGHVOLTAGE     0x02
#define REG_VIEWANGLE       0x03
#define REG_DISPLAY         0x0B
#define REG_CONTRAST        0x0E
#define REG_BRIGHTNESS      0x0F
#define REG_GAMMA1          0x10
#define REG_GAMMA2          0x11
#define REG_GAMMA3          0x12
#define REG_GAMMA4          0x13
#define REG_GAMMA5          0x14
#define REG_GAMMA6          0x15
#define REG_GAMMA7          0x16
#define REG_GAMMA8          0x17


static void backlight(bool enable)
{
    io_setbits32(GPIOA_BASE + GPIO_OUTENB, BIT(30));
    if (enable) {
        io_setbits32(GPIOA_BASE + GPIO_OUT, BIT(30));
    } else {
        io_clrbits32(GPIOA_BASE + GPIO_OUT, BIT(30));
    }
}

static uint8_t reg_read(uint8_t reg)
{
    reg &= 0x7F;
    spi_select(true);
    uint8_t value = spi_xfer16((0x80 | reg) << 8);
    spi_select(false);
    return value;
}

static void reg_write(uint8_t reg, uint8_t value)
{
    reg &= 0x7F;
    spi_select(true);
    spi_xfer16(reg << 8 | value);
    spi_select(false);
}

static void init(fb_t *fb)
{
    (void) fb;

    spi_init();

    io_write32(ALIVE_BASE + ALIVE_PWRGATE, ALIVE_PWRGATE_NPOWERGATING);
    io_write32(ALIVE_BASE + ALIVE_GPIOSET, 0);
    io_write32(ALIVE_BASE + ALIVE_GPIORST, BIT(5));
    udelay(10);
    io_write32(ALIVE_BASE + ALIVE_GPIORST, 0);
    io_write32(ALIVE_BASE + ALIVE_GPIOSET, BIT(5));
    io_write32(ALIVE_BASE + ALIVE_PWRGATE, 0);
    udelay(10);

    if (reg_read(REG_CHIPID) != CHIPID) {
        return;
    }

    /* Power Control: Normal display + HVDE Mode + Line Inversion */
    reg_write(REG_DISPLAY, 0x05);
    /* VCOM High Voltage: VREG1OUT x 0.87 */
    reg_write(REG_HIGHVOLTAGE, 0x32);
    /* VCOM AC Voltage: VREG1OUT x 1.06 */
    reg_write(REG_AMPLITUDE, 0x12);
    /* Gamma Curve */
    reg_write(REG_GAMMA1, 0xA7);
    reg_write(REG_GAMMA2, 0x57);
    reg_write(REG_GAMMA3, 0x73);
    reg_write(REG_GAMMA4, 0x72);
    reg_write(REG_GAMMA5, 0x73);
    reg_write(REG_GAMMA6, 0x55);
    reg_write(REG_GAMMA7, 0x17);
    reg_write(REG_GAMMA8, 0x62);
}

const dp_t dp_primary = {
    .init = init,
    .backlight = backlight,
    .clkgen0 = DPC_CLKGEN0_CLKDIV0(23) | DPC_CLKGEN0_CLKSRCSEL_PLL1 | DPC_CLKGEN0_OUTCLKINV0,
    .clkgen1 = DPC_CLKGEN1_CLKDIV1(0) | DPC_CLKGEN1_CLKSRCSEL_CLKGEN0 | DPC_CLKGEN1_OUTCLKINV1,
    .ctrl0 = DPC_CTRL0_RGBMODE | DPC_CTRL0_INTPEND,
    .width = 320,
    .height = 240,
    .hbp = 36,
    .hfp = 50,
    .hsw = 2,
    .vbp = 17,
    .vfp = 4,
    .vsw = 1,
    .bpp = 8,
};
