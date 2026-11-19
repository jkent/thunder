/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdint.h>

#include "cache.h"
#include "exception.h"
#include "irq.h"
#include "mmu.h"
#include "driver/clock.h"
#include "driver/dma.h"
#include "driver/dram.h"
#include "driver/uart.h"
#include "driver/timer.h"

#include "FreeRTOS.h"
#include "io.h"
#include "task.h"
#include "mach/timer.h"


extern void app_main(void *user);

void register_app_main(void)
{
    static TaskHandle_t task;
    xTaskCreate(app_main, "main", 0x1000, NULL, tskIDLE_PRIORITY + 1, &task);
}

void _init(void)
{
    mmu_init();
    timer_init();

#if PLATFORM_NC600
    uint32_t baudrate = uart0_get_baud_rate();
    clock_init();
    uart0_set_baud_rate(baudrate);
#endif

    exception_init();
    irq_init();
    dma_init();
}

void FreeRTOS_FIQ_Handler( void );

int main(void)
{
    register_app_main();
    vTaskStartScheduler();
}
