/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "driver/nor.h"
#include "driver/timer.h"
#include "lib/io.h"
#include "lib/macros.h"
#include "mach/mcus.h"


static size_t chip_size[2];

#define STATIC_BASE 0x80000000
#define NOR_TOGGLE_BIT BIT(6)

static uint16_t nor_chip_detect(const int num)
{
    const uintptr_t base = STATIC_BASE + (num << 26);

    io_write8(base + 0x5555, 0xAA);
    io_write8(base + 0x2AAA, 0x55);
    io_write8(base + 0x5555, 0x90);

    const uint16_t id = io_read8(base + 0) | (io_read8(base + 1) << 8);

    io_write8(base + 0x5555, 0xAA);
    io_write8(base + 0x2AAA, 0x55);
    io_write8(base + 0x5555, 0xF0);

    return id;
}

static bool nor_wait_busy(const int num, const uint32_t timeout)
{
    const uintptr_t base = STATIC_BASE + (num << 26);
    const uint32_t start = timer_get_us();
    uint8_t byte = io_read8(base + 0x5555);

    do {
        const uint8_t new_byte = io_read8(base + 0x5555);
        if (((new_byte ^ byte) & NOR_TOGGLE_BIT) == 0) {
            return true;
        }
        byte = new_byte;
    } while (timer_get_us() - start < timeout);

    return false;
}

void nor_init(void)
{
    io_clrsetbits32(MCUS_BASE + MCUS_TIMESACCL, 0xf << 0, 0xf << 0); // TSACC0 = 16
    io_clrsetbits32(MCUS_BASE + MCUS_TIMESACCL, 0xf << 4, 0xf << 4); // TSACC1 = 16

    for (int num = 0; num < 2; num++) {
        const uint16_t chip_id = nor_chip_detect(num);
        if ((chip_id & 0xF0FF) == 0xD0BF) {
            chip_size[num] = 4096 << ((chip_id >> 8) & 0xF);
        }
    }
}

size_t nor_chip_size(const int num)
{
    if (num < 0 || num >= 2) {
        return 0;
    }
    return chip_size[num];
}

void nor_read(const int num, void *buf, const uintptr_t addr, const size_t len)
{
    if (num < 0 || num >= 2 || chip_size[num] == 0) {
        return;
    }

    const uintptr_t base = STATIC_BASE + (num << 26);
    const uintptr_t start = MIN(addr, chip_size[num]);
    const uintptr_t end = MIN(addr + len, chip_size[num]);

    for (uintptr_t i = start; i < end; i++) {
        *((uint8_t *) buf + i) = io_read8(base + i);
    }
}

bool nor_write(const int num, const void *buf, const uintptr_t addr, const size_t len)
{
    if (num < 0 || num >= 2 || chip_size[num] == 0) {
        return false;
    }

    const uintptr_t base = STATIC_BASE + (num << 26);
    const uintptr_t start = MIN(addr, chip_size[num]);
    const uintptr_t end = MIN(addr + len, chip_size[num]);

    for (uintptr_t i = start; i < end; i++) {
        io_write8(base + 0x5555, 0xAA);
        io_write8(base + 0x2AAA, 0x55);
        io_write8(base + 0x5555, 0xA0);
        io_write8(base + i, *((uint8_t *) buf + i));
        if (!nor_wait_busy(num, 20)) {
            return false;
        }
    }

    return true;
}

bool nor_sector_erase(const int num, const uintptr_t addr)
{
    if (num < 0 || num >= 2 || chip_size[num] == 0) {
        return false;
    }

    const uintptr_t base = STATIC_BASE + (num << 26);
    if (addr < chip_size[num]) {
        io_write8(base + 0x5555, 0xAA);
        io_write8(base + 0x2AAA, 0x55);
        io_write8(base + 0x5555, 0x80);
        io_write8(base + 0x5555, 0xAA);
        io_write8(base + 0x2AAA, 0x55);
        io_write8(base + addr, 0x30);
    }
    return nor_wait_busy(num, 25000);
}

bool nor_chip_erase(const int num)
{
    if (num < 0 || num >= 2 || chip_size[num] == 0) {
        return false;
    }

    const uintptr_t base = STATIC_BASE + (num << 26);
    io_write8(base + 0x5555, 0xAA);
    io_write8(base + 0x2AAA, 0x55);
    io_write8(base + 0x5555, 0x80);
    io_write8(base + 0x5555, 0xAA);
    io_write8(base + 0x2AAA, 0x55);
    io_write8(base + 0x5555, 0x10);
    return nor_wait_busy(num, 100000);
}
