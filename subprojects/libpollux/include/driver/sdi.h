/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "ksem.h"
#include "lib/mmc.h"
#include "driver/dma.h"


typedef struct sdi_config sdi_config_t;
struct sdi_config {
    uint32_t interface_num;
    uint32_t voltage;
    uint32_t bus_width;
};

typedef struct sdi_data sdi_data_t;
struct sdi_data {
    uint32_t base;
    dma_channel_t *dma;
    ksem_t cd_sem;
    ksem_t dma_sem;
    int irq_status;
    uint32_t cclk_in;
    uint32_t remaining;
    bool acmd;
};

extern mmc_driver_t sdi_driver;
