/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stddef.h>
#include <stdint.h>

#include "driver/dma.h"
#include "io.h"
#include "irq.h"
#include "macros.h"
#include "mach/dma.h"


static dma_channel_t dma_channel[8] = {
    {.base = DMA0_BASE},
    {.base = DMA1_BASE},
    {.base = DMA2_BASE},
    {.base = DMA3_BASE},
    {.base = DMA4_BASE},
    {.base = DMA5_BASE},
    {.base = DMA6_BASE},
    {.base = DMA7_BASE},
};

static void dma_irq(void *arg)
{
    (void) arg;

    for (int i = 0; i < COUNTOF(dma_channel); i++) {
        dma_channel_t *channel = &dma_channel[i];
        if (io_read32(channel->base + DMA_MODE) & DMA_MODE_INTPEND) {
            io_setbits32(channel->base + DMA_MODE, DMA_MODE_INTPEND);
            if (channel->complete) {
                channel->complete(channel);
            }
            break;
        }
    }
}

void dma_init(void)
{
    for (int i = 0; i < COUNTOF(dma_channel); i++) {
        dma_abort(&dma_channel[i]);
    }
    irq_register(IRQN_DMA, dma_irq, NULL);
    irq_enable(IRQN_DMA);
}

dma_channel_t *dma_alloc_channel(void)
{
    for (int i = 0; i < COUNTOF(dma_channel); i++) {
        dma_channel_t *channel = &dma_channel[i];
        if (channel->allocated) {
            continue;
        }
        return channel;
    }
    return NULL;
}

void dma_free_channel(dma_channel_t *channel)
{
    if (channel) {
        dma_abort(channel);
        channel->allocated = false;
    }
}

void dma_abort(dma_channel_t *channel)
{
    io_write32(channel->base + DMA_CMDSTOP, 1);
    io_write32(channel->base + DMA_MODE, DMA_MODE_STOP | DMA_MODE_INTPEND);
    while (io_read32(channel->base + DMA_MODE) & DMA_MODE_RUN)
        ;
    io_write32(channel->base + DMA_MODE, DMA_MODE_INTPEND);
}
