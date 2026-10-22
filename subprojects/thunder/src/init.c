/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */


#include <stdint.h>

#include "arm/cache.h"
#include "driver/mmu.h"
#include "driver/clock.h"
#include "driver/dma.h"
#include "driver/dram.h"
#include "driver/irq.h"
#include "driver/timer.h"
#include "ktask.h"


extern void exception_init(void);
extern void app_main(void);

void register_app_main(void)
{
    static ktask_t task;
    const ktask_info_t task_info = {
        .fn = (ktask_fn_t) app_main,
        .name = "app_main",
        .stack_size = 0x400,
        .priority = 0,
    };
    ktask_register(&task, &task_info);
}

void _init(void)
{
    icache_enable();
    mmu_init();
    timer_init();

    exception_init();
    irq_init();
    dma_init();
}

int main(void)
{
    register_app_main();
    ktask_start();
}
