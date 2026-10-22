/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "mach/dma.h"


typedef struct dma_channel dma_channel_t;
typedef void (*dma_complete_t)(dma_channel_t *channel);

struct dma_channel {
    const uintptr_t base;
    dma_complete_t complete;
    void *user;
    bool allocated;
};

void dma_init(void);
dma_channel_t *dma_alloc_channel(void);
void dma_free_channel(dma_channel_t *channel);
void dma_abort(dma_channel_t *channel);
