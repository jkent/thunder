/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "arm/cache.h"
#include "driver/power.h"
#include "driver/timer.h"
#include "driver/uart.h"
#include "kernel.h"
#include "lib/crc32.h"

#include "../../libpollux/include/lib/atags.h"
#include "comm.h"


void uart_task_fn(void *arg)
{
    (void) arg;

    uint8_t buf[32];
    char *cmdline = NULL;

    while (true) {
        const size_t len = comm_recv(buf, sizeof(buf));

        /* Query */
        if (len == 1 && memcmp(buf, "?", 1) == 0) {
            comm_send("Ok", 2);

        /* Set baud rate */
        } else if (len == 20 && memcmp(buf, "Set baudrate", 13) == 0) {
            const uint32_t baud_rate = *(uint32_t *) &buf[16];
            uart0_set_baud_rate(baud_rate);

        /* Memory write */
        } else if (len == 20 && memcmp(buf, "Mem write", 10) == 0) {
            uint8_t *p = (void *)*(uintptr_t *) &buf[12];
            size_t bytes = *(size_t *) &buf[16];
            uint32_t crc = crc32_init();
            while (bytes--) {
                *p = uart0_getch(true);
                crc = crc32_update(crc, *p++);
            }
            crc = crc32_finalize(crc);
            comm_send(&crc, 4);

        /* Set cmdline */
        } else if (len == 16 && memcmp(buf, "Set cmdline", 12) == 0) {
            size_t bytes = *(size_t *) &buf[12];
            if (cmdline) {
                free(cmdline);
            }
            cmdline = malloc(bytes + 1);
            if (cmdline) {
                for (size_t i = 0; i < bytes; i++) {
                    cmdline[i] = uart0_getch(true);
                }
                cmdline[bytes] = '\0';
            }

        /* Jump */
        } else if (len == 12 && memcmp(buf, "Execute", 8) == 0) {
            dcache_clean_all();
            icache_inv_all();

            void *atags = build_atags(cmdline);
            disable_irqs();
            mmu_disable();
            void (*ep)(uint32_t r0, uint32_t mach_id, uint32_t atags) = (void *)*(uintptr_t *) &buf[8];
            ep(0, 0x7ec, (uintptr_t) atags);

        }
    }
}

void btn_task_fn(void *arg)
{
    (void) arg;

    while (1) {
        ktask_sleep(MS_TO_KTICK(10));
        uint32_t now = timer_get_us();
        power_poll(now);
    }
}

void register_uart_task(void)
{
    static ktask_t task;
    const ktask_info_t task_info = {
        .fn = uart_task_fn,
        .name = "uart",
        .stack_size = 0x400,
    };
    ktask_register(&task, &task_info);
}

void register_btn_task(void)
{
    static ktask_t task;
    const ktask_info_t task_info = {
        .fn = btn_task_fn,
        .name = "btn",
        .stack_size = 0x400,
    };
    ktask_register(&task, &task_info);
}

int main(int argc, char *argv[])
{
    register_btn_task();
    register_uart_task();
    ktask_start();
    return 0;
}
