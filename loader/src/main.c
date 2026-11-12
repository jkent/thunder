/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arm.h"
#include "cache.h"
#include "io.h"
#include "irq.h"
#include "driver/nand.h"
#include "driver/power.h"
#include "gfx/dp.h"
#include "gfx/fb.h"
#if USE_HWECC
#include "lib/bch.h"
#else
#include "lib/secded.h"
#endif
#include "macros.h"
#include "mach/gpio.h"
#include "mach/uart.h"
#include "mmu.h"

#include "early.h"
#include "math.h"


#define DOWN_PORT GPIOC_BASE
#define DOWN_PIN 3

#define MACH_LF1000 0x7EC

int main(char *argv[], int argc)
{
    switch (early_data.boot_mode) {
    case BOOT_MODE_NAND:
        puts("NAND boot");
        nand_boot();
        break;

    case BOOT_MODE_UART:
        uart_boot();
        break;

    case BOOT_MODE_NOR:
        puts("NOR boot");
        nor_boot();
        break;

    default:
        break;
    }

    return EXIT_FAILURE;
}

void nand_boot(void)
{
#if USE_HWECC
    bch_init();
#else
    secded_init();
#endif
    nand_init();
    nand_chip_t *nand = nand_acquire(0, 0);

    uint8_t *data = (uint8_t *) early_data.memory_base + 0x8000;
    uint8_t *p = data;

    uint32_t length = 0;
    int page = 0;
    while (true) {
        if (!nand_read_page(page + NAND_SECTOR_SIZE * 32 / nand->info->page_size, p)) {
            puts("Error reading NAND");
            power_off();
        }
        if (page++ == 0) {
            length = *(uint32_t *) &data[4] + 4;
        }
        if (p - data >= length) {
            break;
        }
        p += nand->info->page_size;
    }

    uint32_t crc32 = *(uint32_t *) &data[length - 4];
    if (early_crc32(data, length - 4, 0) != crc32) {
        puts("NAND CRC error");
        power_off();
    }

    void (*entrypoint)(uint32_t r0, uint32_t mach_id, void *atags) = (void *) data;
    disable_irqs();
    mmu_disable();
    entrypoint(0, MACH_LF1000, NULL);
}

void uart_boot(void)
{
    uint32_t address = early_data.memory_base;

    fb_init(&dp_didj);

    while (true) {
        uint8_t c = early_getc();
        switch (c) {
        case '-':
            io_write16(UART0_BASE + UART_BRD, 1);
            io_write32(UART0_BASE + UART_CLKGEN, 0x272);
            break;

        case '+':
            io_write16(UART0_BASE + UART_BRD, 1);
            io_write32(UART0_BASE + UART_CLKGEN, 0x70);
            break;

        case 'a':
            c = early_getc();
            switch (c) {
            case 'G':
                early_put32le(address);
                break;

            case 'S':
                address = early_get32le();
                break;

            case 'g':
                early_put32le(address & ~0x80000000);
                break;

            case 's':
                address = (early_data.memory_base & 0x80000000) | (early_get32le() & ~0x80000000);
                break;

            default:
                goto unknown;
            }
            break;

        case 'm':
            c = early_getc();
            switch (c) {
            case 'd':
                {
                    uint32_t length = early_get16le() + 1;
                    early_write((void *) address, length);
                    uint32_t crc = early_crc32((void *) address, length, 0);
                    early_put32le(crc);
                    address += length;
                }
            break;

            case 'l':
                {
                    uint32_t length = early_get16le() + 1;
                    early_read((void *) address, length);
                    uint32_t crc = early_crc32((void *) address, length, 0);
                    early_put32le(crc);
                    address += length;
                }
            break;

            case 's':
                early_put32le(early_data.memory_size);
                break;

            default:
                goto unknown;
            }
            break;

        case 'r':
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

void nor_boot(void)
{
    puts("NOR boot");
}
