/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "driver/gpio.h"
#include "io.h"
#include "lib/boot.h"
#include "mach/udc.h"


void kernel_boot(void);
void thunder_boot(void);
void uart_boot(void);

#if PLATFORM_DIDJ
#define DOWN_BUTTON (GPIOC + 3)
#define HOME_BUTTON (GPIOC + 10)

int main(char *argv[], int argc)
{
    // disable UDC PHY
    io_setbits16(UDC_BASE + UDC_PCR, UDC_PCR_PCE);

    if (boot_info.boot_mode == BOOT_MODE_UART || !gpio_get_level(DOWN_BUTTON)) {
        uart_boot();
        return EXIT_FAILURE;
    }

    if (!gpio_get_level(HOME_BUTTON)) {
        thunder_boot();
        return EXIT_FAILURE;
    }

    kernel_boot();
    return EXIT_FAILURE;
}
#endif

#if PLATFORM_NC600
int main(char *argv[], int argc)
{
    // diable UDC PHY
    io_setbits16(UDC_BASE + UDC_PCR, UDC_PCR_PCE);

    if (boot_info.boot_mode == BOOT_MODE_UART) {
        uart_boot();
        return EXIT_FAILURE;
    }

    thunder_boot();
    return EXIT_FAILURE;
}
#endif
