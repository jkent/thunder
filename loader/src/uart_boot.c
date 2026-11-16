/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>

#include "gfx/dp.h"
#include "gfx/fb.h"
#include "io.h"
#include "irq.h"
#include "lib/boot.h"
#include "macros.h"
#include "mach/gpio.h"
#include "mach/uart.h"
#include "mmu.h"

#include "early.h"
#include "uart_boot_screen.h"


void uart_boot(void)
{
    uint32_t address = boot_info.memory_base;

#if PLATFORM_DIDJ
    fb_t *fb = fb_init(&dp_primary);
    fb_load_screen(fb, uart_boot_screen, sizeof(uart_boot_screen));
#endif

    while (true) {
        uint8_t c = early_getc();
        switch (c) {
        case '-': // set 115200 baud
            io_write16(UART0_BASE + UART_BRD, 1);
            io_write32(UART0_BASE + UART_CLKGEN, 0x272);
            break;

        case '+': // set 15000000 baud
            io_write16(UART0_BASE + UART_BRD, 1);
            io_write32(UART0_BASE + UART_CLKGEN, 0x70);
            break;

        case 'a': // address commands
            c = early_getc();
            switch (c) {
            case 'G': // absolute getter
                early_put32le(address);
                break;

            case 'S': // absolute setter
                address = early_get32le();
                break;

            case 'g': // relative (to shadow) getter
                early_put32le(address & ~0x80000000);
                break;

            case 's': // relative (to shadow) setter
                address = (boot_info.memory_base & 0x80000000) | (early_get32le() & ~0x80000000);
                break;

            default:
                goto unknown;
            }
            break;

        case 'm': // memory commands
            c = early_getc();
            switch (c) {
            case 'd': // dump a chunk (up to 64K)
                {
                    uint32_t length = early_get16le() + 1;
                    early_write((void *) address, length);
                    uint32_t crc = early_crc32((void *) address, length, 0);
                    early_put32le(crc);
                    address += length;
                }
            break;

            case 'l': // load a chunk (up to 64K)
                {
                    uint32_t length = early_get16le() + 1;
                    early_read((void *) address, length);
                    uint32_t crc = early_crc32((void *) address, length, 0);
                    early_put32le(crc);
                    address += length;
                }
            break;

            case 's': // get the memory size
                early_put32le(boot_info.memory_size);
                break;

            default:
                goto unknown;
            }
            break;

        case 'r': // run
            {
                void (*entrypoint)(void) = (void *) address;
                disable_irqs();
                mmu_disable();
                entrypoint();
            }
            break;

        unknown:
        default:
            early_putc(0xAA);
        }
    }
}
