/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdlib.h>
#include <stdio.h>

#include "driver/udc.h"
#include "kernel.h"


extern udc_gadget_t thunder_gadget;

extern void register_menu_task(void);

void udc_task_fn(void *arg)
{
    (void) arg;

    udc_bind(&thunder_gadget);
    while (true) {
        udc_task(KTICK_MAX);
    }
}

void register_udc_task(void)
{
    static ktask_t task;
    const ktask_info_t task_info = {
        .fn = udc_task_fn,
        .name = "udc",
        .stack_size = 0x400,
    };
    ktask_register(&task, &task_info);
}

int main(void) {
    register_menu_task();
    register_udc_task();
    ktask_start();
    return 0;
}
