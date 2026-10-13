/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <stdint.h>

#include "arm.h"
#include "driver/irq.h"
#include "lib/io.h"
#include "mach/irq.h"

bool _irq_context;
static irq_handler_t irq_handler_fn[64];
static void *irq_handler_arg[64];

void irq_init(void)
{
    io_write32(IRQ_BASE + IRQ_MASKL, 0xFFFFFFFF);
    io_write32(IRQ_BASE + IRQ_MASKH, 0xFFFFFFFF);
    io_write32(IRQ_BASE + IRQ_MODEL, 0x00000000);
    io_write32(IRQ_BASE + IRQ_MODEH, 0x00000000);
    io_write32(IRQ_BASE + IRQ_PRIORDER, 0x00000000);
    io_write32(IRQ_BASE + IRQ_PENDL, 0xFFFFFFFF);
    io_write32(IRQ_BASE + IRQ_PENDH, 0xFFFFFFFF);
}

void irq_enable(const int num)
{
    uint32_t maskl = io_read32(IRQ_BASE + IRQ_MASKL);
    uint32_t maskh = io_read32(IRQ_BASE + IRQ_MASKH);

    if (num < 0) {
        /* do nothing */
    } else if (num < 32) {
        maskl &= ~(1 << num);
    } else if (num < 64) {
        maskh &= ~(1 << (num - 32));
    }

    io_write32(IRQ_BASE + IRQ_MASKL, maskl);
    io_write32(IRQ_BASE + IRQ_MASKH, maskh);
}

int irq_disable(const int num)
{
    uint32_t maskl = io_read32(IRQ_BASE + IRQ_MASKL);
    uint32_t maskh = io_read32(IRQ_BASE + IRQ_MASKH);
    int disabled = -1;
    uint32_t bit;

    if (num < 0) {
        /* do nothing */
    } else if (num < 32) {
        bit = BIT(num);
        if (!(maskl & bit)) {
            disabled = num;
        }
        maskl |= bit;
    } else if (num < 64) {
        bit = BIT(num - 32);
        if (!(maskh & bit)) {
            disabled = num;
        }
        maskh |= bit;
    }

    io_write32(IRQ_BASE + IRQ_MASKL, maskl);
    io_write32(IRQ_BASE + IRQ_MASKH, maskh);
    return disabled;
}

void irq_set_fiq(const int num, const bool fiq)
{
    uint32_t model = io_read32(IRQ_BASE + IRQ_MODEL);
    uint32_t modeh = io_read32(IRQ_BASE + IRQ_MODEH);

    if (num < 0) {
        /* do nothing */
    } else if (num < 32) {
        if (fiq) {
            model |= 1 << num;
        } else {
            model &= ~(1 << num);
        }
    } else if (num < 64) {
        if (fiq) {
            modeh |= 1 << (num - 32);
        } else {
            modeh &= ~(1 << (num - 32));
        }
    }

    io_write32(IRQ_BASE + IRQ_MODEL, model);
    io_write32(IRQ_BASE + IRQ_MODEH, modeh);
}

static int irq_pending(void)
{
    uint32_t pend = io_read32(IRQ_BASE + IRQ_PENDL);
    if (pend != 0) {
        return (int) (31 - clz(pend));
    }

    pend = io_read32(IRQ_BASE + IRQ_PENDH);
    if (pend != 0) {
        return (int) (63 - clz(pend));
    }

    return -1;
}

static void irq_clear_pending(const int irq)
{
    uint32_t pendl = 0, pendh = 0;

    if (irq < 0) {
        /* do nothing */
    } else if (irq < 32) {
        pendl = 1 << irq;
    } else if (irq < 64) {
        pendh = 1 << (irq - 32);
    }

    io_write32(IRQ_BASE + IRQ_PENDL, pendl);
    io_write32(IRQ_BASE + IRQ_PENDL, pendh);
}

void irq_register(const int irq, const irq_handler_t handler_fn, void *arg)
{
    if (irq < 0) {
        /* do nothing */
    } else if (irq < 64) {
        irq_handler_fn[irq] = handler_fn;
        irq_handler_arg[irq] = arg;
    }
}

void irq_dispatcher(void)
{
    int pending;

    while ((pending = irq_pending()) >= 0) {
        if (irq_handler_fn[pending]) {
            irq_handler_fn[pending](irq_handler_arg[pending]);
        }
        irq_clear_pending(pending);
    }
}
