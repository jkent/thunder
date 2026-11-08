/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <assert.h>
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "arm.h"
#include "cache.h"
#include "driver/clock.h"
#include "driver/dma.h"
#include "driver/sdi.h"
#include "driver/timer.h"
#include "io.h"
#include "irq.h"
#include "lib/mmc.h"
#include "log.h"
#include "mach/clkpwr.h"
#include "mach/gpio.h"
#include "mach/sdi.h"
#include "macros.h"

#if USE_FREERTOS
#include "FreeRTOS.h"
#include "semphr.h"
#endif

static void sdi_sysclock_init(mmc_device_t *mmc)
{
    sdi_data_t *sdi = mmc->driver_data;
    uint32_t best_cclk_in = 0;
    uint32_t best_pll = 1;
    uint32_t best_clkdiv0 = 0;

    for (int pll = 2; pll-- > 0;) {
        const uint32_t pllclk = clock_get_pll(pll);
        for (uint8_t clkdiv0 = 8; clkdiv0-- > 0;) {
            const uint32_t cclk_in = pllclk / (clkdiv0 + 1);
            if (cclk_in > 50000000) {
                break;
            }
            if (cclk_in > best_cclk_in) {
                best_pll = pll;
                best_clkdiv0 = clkdiv0;
                best_cclk_in = cclk_in;
            }
        }
    }

    sdi->cclk_in = best_cclk_in;
    uint32_t pll = best_pll == 0 ? SDI_CLKGEN_CLKSRCSEL_PLL0 : SDI_CLKGEN_CLKSRCSEL_PLL1;
    io_write32(sdi->base + SDI_CLKGEN, pll | SDI_CLKGEN_CLKDIV0(best_clkdiv0));
    io_write32(sdi->base + SDI_SYSCLKENB, SDI_SYSCLKENB_PCLKMODE | SDI_SYSCLKENB_CLKGENENB);
    io_write32(sdi->base + SDI_CLKENA, 0);
}

static int sdi_reset_fsm(mmc_device_t *mmc)
{
    sdi_data_t *sdi = mmc->driver_data;
    uint32_t start = timer_get_us();

    io_clrsetbits32(sdi->base + SDI_CTRL, SDI_CTRL_DMARST | SDI_CTRL_FIFORST, SDI_CTRL_CTRLRST);
    while (io_read32(sdi->base + SDI_CTRL) & SDI_CTRL_CTRLRST) {
        if (timer_get_us() - start > 1000000) {
            return -ETIMEDOUT;
        }
    }
    return 0;
}

static int sdi_reset_dma(mmc_device_t *mmc)
{
    sdi_data_t *sdi = mmc->driver_data;
    uint32_t start = timer_get_us();

    io_clrsetbits32(sdi->base + SDI_CTRL, SDI_CTRL_CTRLRST | SDI_CTRL_FIFORST, SDI_CTRL_DMARST);
    while (io_read32(sdi->base + SDI_CTRL) & SDI_CTRL_DMARST) {
        if (timer_get_us() - start > 1000000) {
            return -ETIMEDOUT;
        }
    }
    return 0;
}

static int sdi_reset_fifo(mmc_device_t *mmc)
{
    sdi_data_t *sdi = mmc->driver_data;
    uint32_t start = timer_get_us();

    io_clrsetbits32(sdi->base + SDI_CTRL, SDI_CTRL_DMARST | SDI_CTRL_CTRLRST, SDI_CTRL_FIFORST);
    while (io_read32(sdi->base + SDI_CTRL) & SDI_CTRL_FIFORST) {
        if (timer_get_us() - start > 1000000) {
            return -ETIMEDOUT;
        }
    }

    return 0;
}

static void sdi_rintsts_clear(mmc_device_t *dev)
{
    sdi_data_t *sdi = dev->driver_data;

    io_write32(sdi->base + SDI_RINTSTS, 0xffffffff);
}

#if USE_FREERTOS
static void sdi_irq_handler(void *arg)
{
    mmc_device_t *mmc = arg;
    sdi_data_t *sdi = mmc->driver_data;

    uint32_t status = io_read32(sdi->base + SDI_MINTSTS);
    io_write32(sdi->base + SDI_RINTSTS, status);

    sdi->irq_status = 0;
    if (status & SDI_INT_HLE) {
        sdi->irq_status = -EIO;
    }
    if (status & SDI_INT_RE) {
        sdi->irq_status = -EIO;
    }
    if (status & SDI_INT_RCRC) {
        sdi->irq_status = -EILSEQ;
    }
    if (status & SDI_INT_RTO) {
        sdi->irq_status = -ETIMEDOUT;
    }
    if (status & SDI_INT_CD) {
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        xSemaphoreGiveFromISR(sdi->cd_sem, &xHigherPriorityTaskWoken);
        /* TODO: switch task... */
    }
}
#endif

static bool sdi_update_clock(mmc_device_t *mmc)
{
    sdi_data_t *sdi = mmc->driver_data;

    do {
        sdi_rintsts_clear(mmc);
        io_write32(sdi->base + SDI_CMD, SDI_CMD_STARTCMD | SDI_CMD_UPDATECLKONLY | SDI_CMD_WAITPRVDAT);

        uint32_t start = timer_get_us();
        while (io_read32(sdi->base + SDI_CMD) & SDI_CMD_STARTCMD) {
            if (timer_get_us() - start > 1000000) {
                return -ETIMEDOUT;
            }
        }
    } while (io_read32(sdi->base + SDI_RINTSTS) & SDI_INT_HLE);

    sdi_rintsts_clear(mmc);
    return 0;
}

static void sdi_set_clock(mmc_device_t *mmc, uint32_t hz)
{
    sdi_data_t *sdi = mmc->driver_data;
    uint32_t clkdiv;

    if (hz >= sdi->cclk_in) {
        clkdiv = 0;
    } else {
        clkdiv = DIV_ROUND_UP(sdi->cclk_in / hz, 2);
    }

    io_write32(sdi->base + SDI_CLKDIV, clkdiv);

    if (clkdiv == 0) {
        mmc->frequency = sdi->cclk_in;
    } else {
        mmc->frequency = sdi->cclk_in / (clkdiv * 2);
    }
}

static int sdi_config_clock(mmc_device_t *mmc, uint32_t hz)
{
    sdi_data_t *sdi = mmc->driver_data;

    io_clrbits32(sdi->base + SDI_CLKENA, SDI_CLKENA_CLKENA);
    sdi_set_clock(mmc, hz);
    sdi_update_clock(mmc);
    io_setbits32(sdi->base + SDI_CLKENA, SDI_CLKENA_CLKENA);
    return sdi_update_clock(mmc);
}

static int sdi_set_ios(mmc_device_t *mmc, uint32_t clk, uint32_t width)
{
    sdi_data_t *sdi = mmc->driver_data;

    if (width == MMC_BUS_WIDTH_4) {
        io_setbits32(sdi->base + SDI_CTYPE, SDI_CTYPE_4BIT);
    } else if (width == MMC_BUS_WIDTH_1) {
        io_clrbits32(sdi->base + SDI_CTYPE, SDI_CTYPE_4BIT);
    } else {
        return -ENOTSUP;
    }

    if (clk && sdi_config_clock(mmc, clk) != 0) {
        return -EINVAL;
    }

    return 0;
}

static int sdi_send_cmd(mmc_device_t *mmc, struct mmc_cmd *cmd)
{
    sdi_data_t *sdi = mmc->driver_data;
    uint32_t flags = SDI_CMD_STARTCMD;
    int err = 0;

    if (cmd->cmd_idx == MMC_CMD(12)) {
        return 0;
    }

    if (cmd->resp_type & MMC_RSP_PRESENT) {
        flags |= SDI_CMD_RSPEXP;
        if (cmd->resp_type & MMC_RSP_136) {
            flags |= SDI_CMD_RSPLEN;
        }
        if (cmd->resp_type & MMC_RSP_CRC) {
            flags |= SDI_CMD_CHKRSPCRC;
        }
    }

    if (cmd->cmd_idx == MMC_CMD(0)) {
        flags |= SDI_CMD_SENDINIT;
    }
    if (cmd->cmd_idx != MMC_CMD(13)) {
        flags |= SDI_CMD_WAITPRVDAT;
    }
    // Read commands
    if ((sdi->acmd == false && cmd->cmd_idx == MMC_CMD(6)) ||
        cmd->cmd_idx == MMC_CMD(17) || cmd->cmd_idx == MMC_CMD(18) ||
        (sdi->acmd == true && cmd->cmd_idx == MMC_ACMD(51))) {
        flags |= SDI_CMD_DATEXP;
    }
    // Write commands
    if (cmd->cmd_idx == MMC_CMD(24) || cmd->cmd_idx == MMC_CMD(25)) {
        flags |= SDI_CMD_RW | SDI_CMD_DATEXP;
    }
    // Read/Write multiple blocks
    if (cmd->cmd_idx == MMC_CMD(18) || cmd->cmd_idx == MMC_CMD(25)) {
        flags |= SDI_CMD_SENDAUTOSTOP;
    }
    sdi->acmd = false;
    if (cmd->cmd_idx == MMC_CMD(55)) {
        sdi->acmd = true;
    }

    sdi_rintsts_clear(mmc);
    io_write32(sdi->base + SDI_INTMSK, SDI_INT_ERROR | SDI_INT_CD);
    io_write32(sdi->base + SDI_CMDARG, cmd->cmd_arg);
    io_write32(sdi->base + SDI_CMD, cmd->cmd_idx | flags);

    // Wait on CD
#if USE_FREERTOS
    if (!xSemaphoreTake(sdi->cd_sem, pdMS_TO_TICKS(100))) {
        err = -ETIMEDOUT;
        goto out;
    }
    if (sdi->irq_status < 0) {
        err = sdi->irq_status;
        goto out;
    }
#endif

    if (cmd->resp_type & MMC_RSP_PRESENT) {
        cmd->resp_data[0] = io_read32(sdi->base + SDI_RESP0);
        if (cmd->resp_type & MMC_RSP_136) {
            cmd->resp_data[1] = io_read32(sdi->base + SDI_RESP1);
            cmd->resp_data[2] = io_read32(sdi->base + SDI_RESP2);
            cmd->resp_data[3] = io_read32(sdi->base + SDI_RESP3);
        }
    }

#if USE_FREERTOS
out:
#endif
    if (err < 0) {
        sdi_reset_fsm(mmc);
        sdi_update_clock(mmc);
    }
    io_write32(sdi->base + SDI_INTMSK, 0);

    return err;
}

#if USE_FREERTOS
static void sdi_dma_complete(dma_channel_t *dma)
{
    mmc_device_t *mmc = dma->user;
    sdi_data_t *sdi = mmc->driver_data;
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    io_setbits32(dma->base + DMA_MODE, DMA_MODE_INTPEND);

    if (sdi->remaining == 0) {
        xSemaphoreGiveFromISR(sdi->dma_sem, &xHigherPriorityTaskWoken);
        return;
    }

    uint32_t chunk = MIN(sdi->remaining, 1 << 16);
    sdi->remaining -= chunk;
    io_write16(dma->base + DMA_LENGTH, chunk - 1);
    io_setbits32(dma->base + DMA_MODE, DMA_MODE_RUN | DMA_MODE_INTENB | DMA_MODE_INTPEND);
}
#endif

static int sdi_prepare(mmc_device_t *mmc, bool write, void *buf, size_t size)
{
    sdi_data_t *sdi = mmc->driver_data;
    size_t block_size = size >= MMC_BLOCK_SIZE ? MMC_BLOCK_SIZE : size;

    io_write32(sdi->base + SDI_BLKSIZ, block_size);
    io_write32(sdi->base + SDI_BYTCNT, size);

#if USE_FREERTOS
    if (write) {
        dcache_clean_range((uintptr_t) buf, size);
        io_write32(sdi->dma->base + DMA_SRCADDR, (uintptr_t) buf);
        io_write32(sdi->dma->base + DMA_DSTADDR, sdi->base);
        size_t chunk = MIN(size, 1 << 16);
        sdi->remaining = size - chunk;
        io_write16(sdi->dma->base + DMA_LENGTH, chunk - 1);
        io_write32(sdi->dma->base + DMA_MODE,
                DMA_MODE_RUN | DMA_MODE_INTENB | DMA_MODE_INTPEND |
                DMA_MODE_DSTNOINC | DMA_MODE_DSTIOMODE | DMA_MODE_DSTIOSIZE32 |
                DMA_MODE_SRCNOREQ | DMA_MODE_SRCIOSIZE32);
    } else {
        io_write32(sdi->dma->base + DMA_SRCADDR, sdi->base);
        io_write32(sdi->dma->base + DMA_DSTADDR, (uintptr_t) buf);
        size_t chunk = MIN(size, 1 << 16);
        sdi->remaining = size - chunk;
        io_write16(sdi->dma->base + DMA_LENGTH, chunk - 1);
        io_write32(sdi->dma->base + DMA_MODE,
                DMA_MODE_RUN | DMA_MODE_INTENB | DMA_MODE_INTPEND |
                DMA_MODE_DSTNOREQ | DMA_MODE_DSTIOSIZE32 |
                DMA_MODE_SRCNOINC | DMA_MODE_SRCIOMODE | DMA_MODE_SRCIOSIZE32);
    }
#endif

    return 0;
}

static int sdi_read(mmc_device_t *mmc, uint32_t lba, void *buf, size_t size)
{
    (void) lba;

    sdi_data_t *sdi = mmc->driver_data;

#if USE_FREERTOS
    // Wait for DMA finished
    if (!xSemaphoreTake(sdi->dma_sem, pdMS_TO_TICKS(2500))) {
        dma_abort(sdi->dma);
        sdi_reset_dma(mmc);
        return -ETIMEDOUT;
    }
#endif

    dcache_inv_range((uintptr_t) buf, size);

    // Wait for DTO
    while (!(io_read32(sdi->base + SDI_RINTSTS) & SDI_INT_DTO))
        ;
    sdi_rintsts_clear(mmc);

    return 0;
}

static int sdi_write(mmc_device_t *mmc, uint32_t lba, const void *buf, size_t size)
{
    (void) lba;

    sdi_data_t *sdi = mmc->driver_data;

#if USE_FREERTOS
    // Wait for DMA finished
    if (!xSemaphoreTake(sdi->dma_sem, pdMS_TO_TICKS(2500))) {
        dma_abort(sdi->dma);
        sdi_reset_dma(mmc);
        return -ETIMEDOUT;
    }
#endif

    // Wait for DTO
    while (!(io_read32(sdi->base + SDI_RINTSTS) & SDI_INT_DTO))
        ;
    sdi_rintsts_clear(mmc);

    return 0;
}

static int sdi_init(mmc_device_t *mmc, void *user)
{
    sdi_data_t *sdi = mmc->driver_data = calloc(1, sizeof(sdi_data_t));
    if (sdi == NULL) {
        return -ENOMEM;
    }

    sdi_config_t config = {0};
    if (user) {
        memcpy(&config, user, sizeof(sdi_config_t));
    }

#if USE_FREERTOS
    sdi->dma = dma_alloc_channel();
    if (sdi->dma == NULL) {
        return -ENOMEM;
    }
    sdi->dma->complete = sdi_dma_complete;
    sdi->dma->user = mmc;
    sdi->dma_sem = xSemaphoreCreateBinary();
    sdi->cd_sem = xSemaphoreCreateBinary();
#endif

    mmc->voltage = config.voltage == 0 ? OCR_VDD_MIN_2V7 : config.voltage;

    switch (config.interface_num) {
    case 0:
        sdi->base = SDI0_BASE;
#if USE_FREERTOS
        io_write16(sdi->dma->base + DMA_REQID, DMA_REQID_SDMMC0);
        irq_register(IRQN_SDI0, sdi_irq_handler, mmc);
        irq_enable(IRQN_SDI0);
#endif
        switch (config.bus_width) {
        case 1:
            mmc->bus_width = MMC_BUS_WIDTH_1;
            io_clrsetbits32(GPIOB_BASE + GPIO_ALTFNL, 0x0000003F, 0x00000015);
            io_clrsetbits32(CLKPWR_BASE + CLKPWR_GPIOADRVL, 0x0000003F, 0x00000015);
            break;
        case 4:
        default:
            mmc->bus_width = MMC_BUS_WIDTH_4;
            io_clrsetbits32(GPIOB_BASE + GPIO_ALTFNL, 0x00000FFF, 0x00000555);
            io_clrsetbits32(CLKPWR_BASE + CLKPWR_GPIOADRVL, 0x00000FFF, 0x00000555);
            break;
        }
        break;

    case 1:
        sdi->base = SDI1_BASE;
#if USE_FREERTOS
        io_write16(sdi->dma->base + DMA_REQID, DMA_REQID_SDMMC1);
        irq_register(IRQN_SDI1, sdi_irq_handler, mmc);
        irq_enable(IRQN_SDI1);
#endif
        switch (config.bus_width) {
        case 1:
            mmc->bus_width = MMC_BUS_WIDTH_1;
            io_clrsetbits32(GPIOB_BASE + GPIO_ALTFNL, 0x0003F000, 0x00015000);
            io_clrsetbits32(CLKPWR_BASE + CLKPWR_GPIOADRVL, 0x0003F000, 0x00015000);
            break;
        case 4:
        default:
            mmc->bus_width = MMC_BUS_WIDTH_4;
            io_clrsetbits32(GPIOB_BASE + GPIO_ALTFNL, 0x00FFF000, 0x00555000);
            io_clrsetbits32(CLKPWR_BASE + CLKPWR_GPIOADRVL, 0x00FFF000, 0x00555000);
            break;
        }
        break;
    default:
        return -EINVAL;
    }

    /* Configure clock */
    sdi_sysclock_init(mmc);

    sdi_reset_fsm(mmc);
    sdi_reset_dma(mmc);
    sdi_reset_fifo(mmc);

    /* Disable DMA and enable interrupts */
    io_setbits32(sdi->base + SDI_CTRL, SDI_CTRL_DMA_ENA | SDI_CTRL_INT_ENA);

    /* Set host data and response timeouts */
    io_write32(sdi->base + SDI_TMOUT, SDI_TMOUT_DTMOUT(0xffffff) | SDI_TMOUT_RSPTMOUT(0xff));

    /* Set sane FIFO thresholds */
    io_write32(sdi->base + SDI_FIFOTH, SDI_FIFOTH_RXTH(8-1) | SDI_FIFOTH_TXTH(8));

    /* Clear interrupt status and mask all interrupts */
    sdi_rintsts_clear(mmc);
    io_write32(sdi->base + SDI_INTMSK, 0);

    return 0;
}

mmc_driver_t sdi_driver = {
    .init       = sdi_init,
    .send_cmd   = sdi_send_cmd,
    .set_ios    = sdi_set_ios,
    .prepare    = sdi_prepare,
    .read       = sdi_read,
    .write      = sdi_write,
};
