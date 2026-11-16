/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdlib.h>
#include <stdio.h>

#include "driver/nand.h"
#include "driver/spi.h"
#include "driver/uart.h"
#include "driver/uart_fifo.h"
#include "gadget/thunder.h"
#if USE_HWECC
#include "lib/bch.h"
#else
#include "lib/secded.h"
#endif
#include "udc/udc.h"

#include "FreeRTOS.h"
#include "task.h"


extern void register_menu_task(void);

void udc_task_fn(void *arg)
{
    (void) arg;

    udc_enable(&thunder_gadget);
    while (true) {
        udc_task(portMAX_DELAY);
    }
}

void register_udc_task(void)
{
    static TaskHandle_t task;
    xTaskCreate(udc_task_fn, "udc", 0x1000, NULL, tskIDLE_PRIORITY + 1, &task);
}

void app_main(void *user)
{
    (void) user;

    //uart0_flush();
    //uart0_fifo_init();
    //uart0_fifo_register_stdio();

    spi_init();
#if USE_HWECC
    bch_init();
#else
    secded_init();
#endif
    nand_init();

#if !PLATFORM_NC600
    register_menu_task();
#endif
    register_udc_task();
}
