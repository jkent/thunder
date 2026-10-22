/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

/* Define a simple and generic interface to access MMC/SD-card devices. */

#include <errno.h>
#include <malloc.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "driver/timer.h"
#include "lib/log.h"
#include "lib/macros.h"
#include "lib/mmc.h"


#define MMC_DEFAULT_MAX_RETRIES     5
#define SEND_OP_COND_MAX_RETRIES    100
#define MULT_BY_512K_SHIFT          19

static int mmc_send_cmd(mmc_device_t *mmc, struct mmc_cmd *cmd)
{
    int ret = mmc->driver->send_cmd(mmc, cmd);
    if (ret < 0) {
        ERROR("MMC send_cmd: %d", ret);
    }

    return ret;
}

static int mmc_device_state(mmc_device_t *mmc)
{
    int retries = 100;

    /* CMD13: Send Status */
    struct mmc_cmd cmd = {
        .cmd_idx = MMC_CMD(13),
        .cmd_arg = mmc->rca << RCA_SHIFT_OFFSET,
        .resp_type = MMC_RESPONSE_R1,
    };

    do {
        if (retries == 0) {
            ERROR("CMD13 retries exhausted");
            return -EIO;
        }
        udelay(1000);

        int ret = mmc_send_cmd(mmc, &cmd);
        if (ret < 0) {
            retries--;
            continue;
        }

        if ((cmd.resp_data[0] & STATUS_SWITCH_ERROR) != 0U) {
            ERROR("status switch error");
            return -EIO;
        }

        retries--;
    } while ((cmd.resp_data[0] & STATUS_READY_FOR_DATA) == 0U);

    return MMC_GET_STATE(cmd.resp_data[0]);
}

static int mmc_sd_switch(mmc_device_t *mmc, uint32_t bus_width)
{
    int retries = MMC_DEFAULT_MAX_RETRIES;
    uint32_t bus_width_arg = 0;

    int ret = mmc->driver->prepare(mmc, false, &mmc->scr, sizeof(mmc->scr));
    if (ret < 0) {
        return ret;
    }

    /* CMD55: Application Specific Command */
    struct mmc_cmd cmd = {
        .cmd_idx = MMC_CMD(55),
        .cmd_arg = mmc->rca << RCA_SHIFT_OFFSET,
        .resp_type = MMC_RESPONSE_R5,
    };
    ret = mmc_send_cmd(mmc, &cmd);
    if (ret < 0) {
        return ret;
    }

    /* ACMD51: Send SCR */
    do {
        cmd.cmd_idx = MMC_ACMD(51);
        cmd.cmd_arg = 0;
        cmd.resp_type = MMC_RESPONSE_R1;
        ret = mmc_send_cmd(mmc, &cmd);
        if ((ret < 0) && (retries == 0)) {
            return ret;
        }

        retries--;
    } while (ret < 0);

    ret = mmc->driver->read(mmc, 0, &mmc->scr, sizeof(mmc->scr));
    if (ret < 0) {
        return ret;
    }

    if (bus_width == MMC_BUS_WIDTH_4) {
        bus_width_arg = 2;
    }

    /* CMD55: Application Specific Command */
    cmd.cmd_idx = MMC_CMD(55);
    cmd.cmd_arg = mmc->rca << RCA_SHIFT_OFFSET;
    cmd.resp_type = MMC_RESPONSE_R5;
    ret = mmc_send_cmd(mmc, &cmd);
    if (ret < 0) {
        return ret;
    }

    /* ACMD6: SET_BUS_WIDTH */
    cmd.cmd_idx = MMC_ACMD(6);
    cmd.cmd_arg = bus_width_arg;
    cmd.resp_type = MMC_RESPONSE_R1;
    ret = mmc_send_cmd(mmc, &cmd);
    if (ret < 0) {
        return ret;
    }

    do {
        ret = mmc_device_state(mmc);
        if (ret < 0) {
            return ret;
        }
    } while (ret == MMC_STATE_PRG);

    return 0;
}

static int sdi_set_ios(mmc_device_t *mmc, uint32_t clk, uint32_t bus_width)
{
    int ret = mmc_sd_switch(mmc, bus_width);
    if (ret < 0) {
        return ret;
    }

    return mmc->driver->set_ios(mmc, clk, bus_width);
}

static int mmc_fill_device_info(mmc_device_t *mmc)
{
    uint64_t c_size;
    int ret = 0;

    switch (mmc->type) {
    case MMC_IS_SD:
        mmc->block_size = BIT(mmc->csd.mmc.read_bl_len);
        c_size = ((uint64_t)mmc->csd.mmc.c_size_high << 2U) | (uint64_t)mmc->csd.mmc.c_size_low;
        mmc->size = (c_size + 1U) * BIT64(mmc->csd.mmc.c_size_mult + 2U) * mmc->block_size;
        break;

    case MMC_IS_SD_HC:
        mmc->block_size = MMC_BLOCK_SIZE;
        c_size = ((uint64_t)mmc->csd.sd.c_size_high << 16) | (uint64_t)mmc->csd.sd.c_size_low;
        mmc->size = (c_size + 1U) << MULT_BY_512K_SHIFT;
        break;

    default:
        ret = -EINVAL;
        break;
    }

    if (ret < 0) {
        return ret;
    }

    return 0;
}

static int sd_switch(mmc_device_t *mmc, uint32_t mode, unsigned char group, unsigned char func)
{
    uint32_t group_shift = (group - 1U) * 4U;
    uint32_t group_mask = GENMASK(group_shift + 3U,  group_shift);

    int ret = mmc->driver->prepare(mmc, false, &mmc->sd_switch_status, sizeof(mmc->sd_switch_status));
    if (ret < 0) {
        return ret;
    }

    /* MMC CMD6: SWITCH_FUNC */
    uint32_t arg = mode | SD_SWITCH_ALL_GROUPS_MASK;
    arg &= ~group_mask;
    arg |= func << group_shift;
    struct mmc_cmd cmd = {
        .cmd_idx = MMC_CMD(6),
        .cmd_arg = arg,
        .resp_type = MMC_RESPONSE_R1,
    };
    ret = mmc_send_cmd(mmc, &cmd);
    if (ret < 0) {
        return ret;
    }

    return mmc->driver->read(mmc, 0, &mmc->sd_switch_status, sizeof(mmc->sd_switch_status));
}

static int sd_send_op_cond(mmc_device_t *mmc)
{
    for (int n = 0; n < SEND_OP_COND_MAX_RETRIES; n++) {
        /* CMD55: Application Specific Command */
        struct mmc_cmd cmd = {
            .cmd_idx = MMC_CMD(55),
            .cmd_arg = 0,
            .resp_type = MMC_RESPONSE_R1,
        };
        int ret = mmc_send_cmd(mmc, &cmd);
        if (ret < 0) {
            return ret;
        }

        /* ACMD41: SD_SEND_OP_COND */
        cmd.cmd_idx = MMC_ACMD(41);
        cmd.cmd_arg = OCR_HCS | mmc->voltage;
        cmd.resp_type = MMC_RESPONSE_R3;
        ret = mmc_send_cmd(mmc, &cmd);
        if (ret < 0) {
            return ret;
        }

        if ((cmd.resp_data[0] & OCR_POWERUP) != 0U) {
            mmc->ocr = cmd.resp_data[0];
            if ((mmc->ocr & OCR_HCS) != 0U) {
                mmc->type = MMC_IS_SD_HC;
            } else {
                mmc->type = MMC_IS_SD;
            }
            return 0;
        }

        mdelay(10);
    }

    return -EIO;
}

static int mmc_reset_to_idle(mmc_device_t *mmc)
{
    /* CMD0: reset to IDLE */
    struct mmc_cmd cmd = {
        .cmd_idx = MMC_CMD(0),
        .cmd_arg = 0,
        .resp_type = MMC_RESPONSE_NONE,
    };
    int ret = mmc_send_cmd(mmc, &cmd);
    if (ret < 0) {
        return ret;
    }

    mdelay(2);

    return 0;
}

static int mmc_detect(mmc_device_t *mmc)
{
    uint32_t saved_frequency = mmc->frequency;
    mmc->driver->set_ios(mmc, MMC_BOOT_CLK_RATE, MMC_BUS_WIDTH_1);
    mmc->frequency = saved_frequency;

    int ret = mmc_reset_to_idle(mmc);
    if (ret < 0) {
        return ret;
    }

    /* CMD8: Send Interface Condition Command */
    struct mmc_cmd cmd = {
        .cmd_idx = MMC_CMD(8),
        .cmd_arg = VHS_2_7_3_6_V | CMD8_CHECK_PATTERN,
        .resp_type = MMC_RESPONSE_R5,
    };
    ret = mmc_send_cmd(mmc, &cmd);

    if ((ret == 0) && ((cmd.resp_data[0] & 0xffU) == CMD8_CHECK_PATTERN)) {
        ret = sd_send_op_cond(mmc);
    }
    if (ret < 0) {
        return ret;
    }

    /* CMD2: Card Identification */
    cmd.cmd_idx = MMC_CMD(2);
    cmd.cmd_arg = 0;
    cmd.resp_type = MMC_RESPONSE_R2;
    ret = mmc_send_cmd(mmc, &cmd);
    if (ret < 0) {
        return ret;
    }

    /* CMD3: Set Relative Address */
    cmd.cmd_idx = MMC_CMD(3);
    cmd.cmd_arg = 0;
    cmd.resp_type = MMC_RESPONSE_R6;
    ret = mmc_send_cmd(mmc, &cmd);
    if (ret < 0) {
        return ret;
    }

    mmc->rca = (cmd.resp_data[0] & 0xFFFF0000U) >> 16;

    /* CMD9: CSD Register */
    cmd.cmd_idx = MMC_CMD(9);
    cmd.cmd_arg = mmc->rca << RCA_SHIFT_OFFSET;
    cmd.resp_type = MMC_RESPONSE_R2;
    ret = mmc_send_cmd(mmc, &cmd);
    if (ret < 0) {
        return ret;
    }

    memcpy(&mmc->csd, &cmd.resp_data, sizeof(cmd.resp_data));

    /* CMD7: Select Card */
    cmd.cmd_idx = MMC_CMD(7);
    cmd.cmd_arg = mmc->rca << RCA_SHIFT_OFFSET;
    cmd.resp_type = MMC_RESPONSE_R1;
    ret = mmc_send_cmd(mmc, &cmd);
    if (ret < 0) {
        return ret;
    }

    do {
        ret = mmc_device_state(mmc);
        if (ret < 0) {
            return ret;
        }
    } while (ret != MMC_STATE_TRAN);

    if (mmc->frequency < 25000000) {
        mmc->frequency = 25000000;
    }
    ret = sdi_set_ios(mmc, mmc->frequency, mmc->bus_width);
    if (ret < 0) {
        return ret;
    }

    ret = mmc_fill_device_info(mmc);
    if (ret < 0) {
        return ret;
    }

    if (mmc->type == MMC_IS_SD_HC) {
        /* Try to switch to High Speed Mode */
        ret = sd_switch(mmc, SD_SWITCH_FUNC_CHECK, 1U, 1U);
        if (ret < 0) {
            return ret;
        }

        if ((mmc->sd_switch_status.support_g1 & BIT(9)) == 0U) {
            /* High speed not supported, keep default speed */
            return 0;
        }

        ret = sd_switch(mmc, SD_SWITCH_FUNC_SWITCH, 1U, 1U);
        if (ret < 0) {
            return ret;
        }

        if ((mmc->sd_switch_status.sel_g2_g1 & 0x1U) == 0U) {
            /* Cannot switch to high speed, keep default speed */
            return 0;
        }

        if (mmc->frequency < 50000000) {
            mmc->frequency = 50000000;
        }
        ret = mmc->driver->set_ios(mmc, mmc->frequency, mmc->bus_width);
    }

    return ret;
}

int mmc_read_blocks(mmc_device_t *mmc, uint32_t lba, void *buf, size_t size)
{
    int ret;
    struct mmc_cmd cmd;

    ret = mmc->driver->prepare(mmc, false, buf, size);
    if (ret < 0) {
        return ret;
    }

    if (size > MMC_BLOCK_SIZE) {
        /* CMD18: Read Multiple Block */
        cmd.cmd_idx = MMC_CMD(18);
    } else {
        /* CMD17: Read Single Block */
        cmd.cmd_idx = MMC_CMD(17);
    }
    if (((mmc->ocr & OCR_ACCESS_MODE_MASK) == OCR_BYTE_MODE) && (mmc->type != MMC_IS_SD_HC)) {
        cmd.cmd_arg = lba * MMC_BLOCK_SIZE;
    } else {
        cmd.cmd_arg = lba;
    }
    cmd.resp_type = MMC_RESPONSE_R1;
    ret = mmc_send_cmd(mmc, &cmd);
    if (ret < 0) {
        return ret;
    }

    ret = mmc->driver->read(mmc, lba, buf, size);
    if (ret < 0) {
        return ret;
    }

    /* Wait buffer empty */
    do {
        ret = mmc_device_state(mmc);
        if (ret < 0) {
            return ret;
        }
    } while ((ret != MMC_STATE_TRAN) && (ret != MMC_STATE_DATA));

    if (size > MMC_BLOCK_SIZE) {
        /* CMD12: Stop Transmission */
        cmd.cmd_idx = MMC_CMD(12);
        cmd.cmd_arg = 0;
        cmd.resp_type = MMC_RESPONSE_R1B;
        ret = mmc_send_cmd(mmc, &cmd);
        if (ret < 0) {
            return ret;
        }
    }

    return 0;
}

int mmc_write_blocks(mmc_device_t *mmc, uint32_t lba, const void *buf, size_t size)
{
    struct mmc_cmd cmd;

    int ret = mmc->driver->prepare(mmc, true, (void *)buf, size);
    if (ret < 0) {
        return ret;
    }

    if (size > MMC_BLOCK_SIZE) {
        /* CMD25: Write Multiple Block */
        cmd.cmd_idx = MMC_CMD(25);
    } else {
        /* CMD24: Write Single Block */
        cmd.cmd_idx = MMC_CMD(24);
    }
    if ((mmc->ocr & OCR_ACCESS_MODE_MASK) == OCR_BYTE_MODE) {
        cmd.cmd_arg = lba * MMC_BLOCK_SIZE;
    } else {
        cmd.cmd_arg = lba;
    }
    cmd.resp_type = MMC_RESPONSE_R1;
    ret = mmc_send_cmd(mmc, &cmd);
    if (ret < 0) {
        return ret;
    }

    ret = mmc->driver->write(mmc, lba, buf, size);
    if (ret < 0) {
        return ret;
    }

    /* Wait buffer empty */
    do {
        ret = mmc_device_state(mmc);
        if (ret < 0) {
            return ret;
        }
    } while ((ret != MMC_STATE_TRAN) && (ret != MMC_STATE_RCV));

    if (size > MMC_BLOCK_SIZE) {
        /* CMD12: Stop Transmission */
        cmd.cmd_idx = MMC_CMD(12);
        cmd.cmd_arg = 0;
        cmd.resp_type = MMC_RESPONSE_R1B;
        ret = mmc_send_cmd(mmc, &cmd);
        if (ret < 0) {
            return ret;
        }
    }

    return 0;
}

int mmc_erase_blocks(mmc_device_t *mmc, uint32_t lba, size_t size)
{
    /* CMD35: Erase Group Start */
    struct mmc_cmd cmd = {
        .cmd_idx = MMC_CMD(35),
        .cmd_arg = lba,
        .resp_type = MMC_RESPONSE_R1,
    };
    int ret = mmc_send_cmd(mmc, &cmd);
    if (ret < 0) {
        return ret;
    }

    /* CMD36: Erase Group End */
    cmd.cmd_idx = MMC_CMD(36);
    cmd.cmd_arg = lba + (size / MMC_BLOCK_SIZE) - 1U;
    cmd.resp_type = MMC_RESPONSE_R1;
    ret = mmc_send_cmd(mmc, &cmd);
    if (ret < 0) {
        return ret;
    }

    /* CMD38: Erase */
    cmd.cmd_idx = MMC_CMD(38);
    cmd.cmd_arg = lba;
    cmd.resp_type = MMC_RESPONSE_R1B;
    ret = mmc_send_cmd(mmc, &cmd);
    if (ret < 0) {
        return ret;
    }

    do {
        ret = mmc_device_state(mmc);
        if (ret < 0) {
            return ret;
        }
    } while (ret != MMC_STATE_TRAN);

    return 0;
}

mmc_device_t *mmc_init(mmc_driver_t *driver, void *user)
{
    mmc_device_t *mmc = memalign(8, sizeof(mmc_device_t));
    memset(mmc, 0, sizeof(mmc_device_t));

    mmc->driver = driver;
    int ret = driver->init(mmc, user);
    if (ret < 0) {
        free(mmc);
        return NULL;
    }

    if (mmc_detect(mmc) < 0) {
        free(mmc);
        return NULL;
    }

    return mmc;
}
