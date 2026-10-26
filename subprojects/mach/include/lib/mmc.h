/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdalign.h>
#include <stddef.h>
#include <stdint.h>

#include "lib/macros.h"


#define MMC_BLOCK_SIZE                  U(512)
#define MMC_BLOCK_MASK                  (MMC_BLOCK_SIZE - U(1))
#define MMC_BOOT_CLK_RATE               (400 * 1000)

#define MMC_CMD(_x)                     U(_x)
#define MMC_ACMD(_x)                    U(_x)

#define OCR_POWERUP                     BIT(31U)
#define OCR_HCS                         BIT(30U)
#define OCR_BYTE_MODE                   (U(0) << 29U)
#define OCR_SECTOR_MODE                 (U(2) << 29U)
#define OCR_ACCESS_MODE_MASK            (U(3) << 29U)
#define OCR_3_5_3_6                     BIT(23U)
#define OCR_3_4_3_5                     BIT(22U)
#define OCR_3_3_3_4                     BIT(21U)
#define OCR_3_2_3_3                     BIT(20U)
#define OCR_3_1_3_2                     BIT(19U)
#define OCR_3_0_3_1                     BIT(18U)
#define OCR_2_9_3_0                     BIT(17U)
#define OCR_2_8_2_9                     BIT(16U)
#define OCR_2_7_2_8                     BIT(15U)
#define OCR_VDD_MIN_2V7                 GENMASK(23U, 15U)
#define OCR_VDD_MIN_2V0                 GENMASK(14U, 8U)
#define OCR_VDD_MIN_1V7                 BIT(7U)

#define MMC_RSP_PRESENT                 BIT(0U)
#define MMC_RSP_136                     BIT(1U)        /* 136 bit response */
#define MMC_RSP_CRC                     BIT(2U)        /* expect valid crc */
#define MMC_RSP_CMD_IDX                 BIT(3U)        /* response contains cmd idx */
#define MMC_RSP_BUSY                    BIT(4U)        /* device may be busy */

/* JEDEC 4.51 chapter 6.12 */
#define MMC_RESPONSE_R1                 (MMC_RSP_PRESENT | MMC_RSP_CMD_IDX | MMC_RSP_CRC)
#define MMC_RESPONSE_R1B                (MMC_RESPONSE_R1 | MMC_RSP_BUSY)
#define MMC_RESPONSE_R2                 (MMC_RSP_PRESENT | MMC_RSP_136 | MMC_RSP_CRC)
#define MMC_RESPONSE_R3                 (MMC_RSP_PRESENT)
#define MMC_RESPONSE_R4                 (MMC_RSP_PRESENT)
#define MMC_RESPONSE_R5                 (MMC_RSP_PRESENT | MMC_RSP_CRC | MMC_RSP_CMD_IDX)
#define MMC_RESPONSE_R6                 (MMC_RSP_PRESENT | MMC_RSP_CRC | MMC_RSP_CMD_IDX)
#define MMC_RESPONSE_R7                 (MMC_RSP_PRESENT | MMC_RSP_CRC | MMC_RSP_CMD_IDX)
#define MMC_RESPONSE_NONE               0U

/* Value randomly chosen for eMMC RCA, it should be > 1 */
#define RCA_SHIFT_OFFSET                16

/* Values in EXT CSD register */
#define MMC_BUS_WIDTH_1                 U(0)
#define MMC_BUS_WIDTH_4                 U(1)

#define CSD_TRAN_SPEED_UNIT_MASK        GENMASK(2, 0)
#define CSD_TRAN_SPEED_MULT_MASK        GENMASK(6, 3)
#define CSD_TRAN_SPEED_MULT_SHIFT       3

#define STATUS_CURRENT_STATE(x)         (((x) & 0xf) << 9)
#define STATUS_READY_FOR_DATA           BIT(8)
#define STATUS_SWITCH_ERROR             BIT(7)
#define MMC_GET_STATE(x)                (((x) >> 9) & 0xf)
#define MMC_STATE_IDLE                  0
#define MMC_STATE_READY                 1
#define MMC_STATE_IDENT                 2
#define MMC_STATE_STBY                  3
#define MMC_STATE_TRAN                  4
#define MMC_STATE_DATA                  5
#define MMC_STATE_RCV                   6
#define MMC_STATE_PRG                   7
#define MMC_STATE_DIS                   8
#define MMC_STATE_BTST                  9
#define MMC_STATE_SLP                   10

#define MMC_FLAG_CMD23                  (U(1) << 0)
#define MMC_FLAG_SD_CMD6                (U(1) << 1)

#define CMD8_CHECK_PATTERN              U(0xAA)
#define VHS_2_7_3_6_V                   BIT(8)

#define SD_SCR_BUS_WIDTH_1              BIT(8)
#define SD_SCR_BUS_WIDTH_4              BIT(10)

#define SD_SWITCH_FUNC_CHECK            0U
#define SD_SWITCH_FUNC_SWITCH           BIT(31)
#define SD_SWITCH_ALL_GROUPS_MASK       GENMASK(23, 0)

typedef struct mmc_cmd mmc_cmd_t;
struct mmc_cmd {
    uint32_t cmd_idx;
    uint32_t cmd_arg;
    uint32_t resp_type;
    uint32_t resp_data[4];
};

struct mmc_csd_emmc {
    uint32_t not_used:              1;
    uint32_t crc:                   7;
    uint32_t ecc:                   2;
    uint32_t file_format:           2;
    uint32_t tmp_write_protect:     1;
    uint32_t perm_write_protect:    1;
    uint32_t copy:                  1;
    uint32_t file_format_grp:       1;

    uint32_t reserved_1:            5;
    uint32_t write_bl_partial:      1;
    uint32_t write_bl_len:          4;
    uint32_t r2w_factor:            3;
    uint32_t default_ecc:           2;
    uint32_t wp_grp_enable:         1;

    uint32_t wp_grp_size:           5;
    uint32_t erase_grp_mult:        5;
    uint32_t erase_grp_size:        5;
    uint32_t c_size_mult:           3;
    uint32_t vdd_w_curr_max:        3;
    uint32_t vdd_w_curr_min:        3;
    uint32_t vdd_r_curr_max:        3;
    uint32_t vdd_r_curr_min:        3;
    uint32_t c_size_low:            2;

    uint32_t c_size_high:           10;
    uint32_t reserved_2:            2;
    uint32_t dsr_imp:               1;
    uint32_t read_blk_misalign:     1;
    uint32_t write_blk_misalign:    1;
    uint32_t read_bl_partial:       1;
    uint32_t read_bl_len:           4;
    uint32_t ccc:                   12;

    uint32_t tran_speed:            8;
    uint32_t nsac:                  8;
    uint32_t taac:                  8;
    uint32_t reserved_3:            2;
    uint32_t spec_vers:             4;
    uint32_t csd_structure:         2;
};

struct mmc_csd_sd_v2 {
    uint32_t not_used:              1;
    uint32_t crc:                   7;
    uint32_t reserved_1:            2;
    uint32_t file_format:           2;
    uint32_t tmp_write_protect:     1;
    uint32_t perm_write_protect:    1;
    uint32_t copy:                  1;
    uint32_t file_format_grp:       1;

    uint32_t reserved_2:            5;
    uint32_t write_bl_partial:      1;
    uint32_t write_bl_len:          4;
    uint32_t r2w_factor:            3;
    uint32_t reserved_3:            2;
    uint32_t wp_grp_enable:         1;

    uint32_t wp_grp_size:           7;
    uint32_t sector_size:           7;
    uint32_t erase_block_en:        1;
    uint32_t reserved_4:            1;
    uint32_t c_size_low:            16;

    uint32_t c_size_high:           6;
    uint32_t reserved_5:            6;
    uint32_t dsr_imp:               1;
    uint32_t read_blk_misalign:     1;
    uint32_t write_blk_misalign:    1;
    uint32_t read_bl_partial:       1;
    uint32_t read_bl_len:           4;
    uint32_t ccc:                   12;

    uint32_t tran_speed:            8;
    uint32_t nsac:                  8;
    uint32_t taac:                  8;
    uint32_t reserved_6:            6;
    uint32_t csd_structure:         2;
};

typedef struct sd_switch_status sd_switch_status_t;
struct sd_switch_status {
    uint16_t max_current;
    uint16_t support_g6;
    uint16_t support_g5;
    uint16_t support_g4;
    uint16_t support_g3;
    uint16_t support_g2;
    uint16_t support_g1;
    uint8_t sel_g6_g5;
    uint8_t sel_g4_g3;
    uint8_t sel_g2_g1;
    uint8_t data_struct_ver;
    uint16_t busy_g6;
    uint16_t busy_g5;
    uint16_t busy_g4;
    uint16_t busy_g3;
    uint16_t busy_g2;
    uint16_t busy_g1;
    uint16_t reserved[17];
};

typedef enum mmc_device_type mmc_device_type_t;
enum mmc_device_type {
    MMC_IS_SD,
    MMC_IS_SD_HC,
};

typedef struct mmc_device mmc_device_t;
typedef struct mmc_driver mmc_driver_t;
struct mmc_device {
    mmc_driver_t *driver;
    void *driver_data;
    uint32_t voltage;
    uint32_t bus_width;
    uint32_t frequency;
    uint32_t block_size;
    uint32_t ocr;
    uint32_t rca;
    mmc_device_type_t type;
    uint64_t size;
    alignas(16) struct sd_switch_status sd_switch_status;
    alignas(16) uint32_t scr[2];
    union {
        struct mmc_csd_emmc mmc;
        struct mmc_csd_sd_v2 sd;
    } csd;
};

struct mmc_driver {
    int (*init)(mmc_device_t *mmc, void *user);
    int (*send_cmd)(mmc_device_t *mmc, mmc_cmd_t *cmd);
    int (*set_ios)(mmc_device_t *mmc, uint32_t clk, uint32_t width);
    int (*prepare)(mmc_device_t *mmc, bool write, void *buf, size_t size);
    int (*read)(mmc_device_t *mmc, uint32_t lba, void *buf, size_t size);
    int (*write)(mmc_device_t *mmc, uint32_t lba, const void *buf, size_t size);
};

int mmc_read_blocks(mmc_device_t *mmc, uint32_t lba, void *buf, size_t size);
int mmc_write_blocks(mmc_device_t *mmc, uint32_t lba, const void *buf, size_t size);
int mmc_erase_blocks(mmc_device_t *mmc, uint32_t lba, size_t size);
mmc_device_t *mmc_init(mmc_driver_t *driver, void *driver_data);
