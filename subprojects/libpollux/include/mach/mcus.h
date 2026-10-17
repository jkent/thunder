/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "lib/macros.h"


#define MCUS_BASE (0xC0015800)

#define MCUS_REG(x) (x)

/* Static Bus Width Register */
#define MCUS_BW                                 MCUS_REG(0x00)
    #define MCUS_BW_MASK(x)                     BIT(x)
    #define MCUS_BW_8BIT(x)                     (0 << (x))
    #define MCUS_BW_16BIT(x)                    (1 << (x))

/* Static tACS Register */
#define MCUS_TACS                               MCUS_REG(0x04)
    #define MCUS_TACS_MASK(x)                   (3 << (x))
    #define MCUS_TACS_CYC(x, c)                 (((c) ? (c) - 1 : 3) << (x))

/* Static tCOS Register */
#define MCUS_TCOS                               MCUS_REG(0x08)
    #define MCUS_TCOS_MASK(x)                   (3 << (x))
    #define MCUS_TCOS_CYC(x, c)                 (((c) ? (c) - 1 : 3) << (x))

/* Static tACC Low Register */
#define MCUS_TACCL                              MCUS_REG(0x0c)
    #define MCUS_TACCL_MASK(x)                  (15 << (x))
    #define MCUS_TACCL_CYC(x, c)                (((c) - 1) << (x))

/* Static tACC High Register */
#define MCUS_TACCH                              MCUS_REG(0x10)
    #define MCUS_TACCH_MASK(x)                  (15 << (x))
    #define MCUS_TACCH_CYC(x, c)                (((c) - 1) << (x))

/* Static tSACC Low Register */
#define MCUS_TSACCL                             MCUS_REG(0x14)
    #define MCUS_TSACCL_MASK(x)                 (15 << (x))
    #define MCUS_TSACCL_CYC(x, c)               (((c) - 1) << (x))

/* Static tACC High Register */
#define MCUS_TSACCH                             MCUS_REG(0x18)
    #define MCUS_TSACCH_MASK(x)                 (15 << (x))
    #define MCUS_TSACCH_CYC(x, c)               (((c) - 1) << (x))

/* Static tCOH Register */
#define MCUS_TCOH                               MCUS_REG(0x24)
    #define MCUS_TCOH_MASK(x)                   (3 << (x))
    #define MCUS_TCOH_CYC(x, c)                 (((c) ? (c) - 1 : 3) << (x))

/* Static tCAH Register */
#define MCUS_TCAH                               MCUS_REG(0x28)
    #define MCUS_TCAH_MASK(x)                   (3 << (x))
    #define MCUS_TCAH_CYC(x, c)                 (((c) ? (c) - 1 : 3) << (x))

/* Burst Control Low Register */
#define MCUS_BURSTL                             MCUS_REG(0x2c)
    #define MCUS_BURSTL_MASK(x)                 (3 << (x))
    #define MCUS_BURSTL_DISABLE(x)              (0 << (x))
    #define MCUS_BURSTL_4BYTE(x)                (1 << (x))
    #define MCUS_BURSTL_8BYTE(x)                (2 << (x))
    #define MCUS_BURSTL_16BYTE(x)               (3 << (x))

/* Bust Control High Register */
#define MCUS_BURSTH                             MCUS_REG(0x30)
    #define MCUS_BURSTH_MASK(x)                 (3 << (x))
    #define MCUS_BURSTH_DISABLE(x)              (0 << (x))
    #define MCUS_BURSTH_4BYTE(x)                (1 << (x))
    #define MCUS_BURSTH_8BYTE(x)                (2 << (x))
    #define MCUS_BURSTH_16BYTE(x)               (3 << (x))

/* Wait Control Register */
#define MCUS_WAIT                               MCUS_REG(0x34)
    #define MCUS_WAIT_MASK(x)                   (3 << (x))
    #define MCUS_WAIT_DISABLE                   (0 << (x))
    #define MCUS_WAIT_HIGH                      (2 << (x))
    #define MCUS_WAIT_LOW                       (3 << (x))

/* NAND Flash Control Register */
#define MCUS_NFCONTROL                          MCUS_REG(0x74)
    #define MCUS_NFCONTROL_IRQPEND              BIT(15)
    #define MCUS_NFCONTROL_ECCRST               BIT(11)
    #define MCUS_NFCONTROL_RNB                  BIT(9)
    #define MCUS_NFCONTROL_IRQENB               BIT(8)
    #define MCUS_NFCONTROL_NFBOOTENB            BIT(5)
    #define MCUS_NFCONTROL_NFTYPE_MASK          (3 << 3)
    #define MCUS_NFCONTROL_NFTYPE_SB3           (0 << 3)
    #define MCUS_NFCONTROL_NFTYPE_SB4           (1 << 3)
    #define MCUS_NFCONTROL_NFTYPE_LB4           (2 << 3)
    #define MCUS_NFCONTROL_NFTYPE_LB5           (3 << 3)
    #define MCUS_NFCONTROL_NFBANK               BIT(0)

/* NAND Flash ECC Encoder Low Register */
#define MCUS_NFECCL                             MCUS_REG(0x78)

/* NAND Flash ECC Encoder High Register */
#define MCUS_NFECCH                             MCUS_REG(0x7c)

/* NAND Flash ECC Decoder Low Register */
#define MCUS_NFORGECCL                          MCUS_REG(0x80)

/* NAND Flash ECC Decoder High Register */
#define MCUS_NFORGECCH                          MCUS_REG(0x84)

/* NAND Flash Data Count Register */
#define MCUS_NFCNT                              MCUS_REG(0x88)
    #define MCUS_NFCNT_WRITE(x)                 ((x) >> 16)
    #define MCUS_NFCNT_READ(x)                  ((x) >> 0)

/* NAND Flash ECC Status Register */
#define MCUS_NFECCSTATUS                        MCUS_REG(0x8c)
    #define MCUS_NFECCSTATUS_DECERR             BIT(2)
    #define MCUS_NFECCSTATUS_DECDONE            BIT(1)
    #define MCUS_NFECCSTATUS_ENCDONE            BIT(0)

/* NAND Flash ECC Syndrome 1/3 Register */
#define MCUS_NFSYNDROME31                       MCUS_REG(0x90)
    #define MCUS_NFSYNDROME31_SYNDROME3(x)      (((x) >> 13) & GENMASK(12, 0))
    #define MCUS_NFSYNDROME31_SYNDROME1(x)      (x & GENMASK(12, 0))

/* NAND Flash ECC Syndrome 5/7  Register */
#define MCUS_NFSYNDROME75                       MCUS_REG(0x94)
    #define MCUS_NFSYNDROME75_SYNDROME7(x)      (((x) >> 13) & GENMASK(12, 0))
    #define MCUS_NFSYNDROME75_SYNDROME5(x)      (x & GENMASK(12, 0))


#define NAND_BASE (0xAC000000)

#define NAND_REG(x) (x)

/* NAND Flash Data Register (Allows for up to 32-bit DMA) */
#define NAND_DATA                       NAND_REG(0x00)

/* NAND Flash Command Register */
#define NAND_CMD                        NAND_REG(0x10)

/* NAND Flash Address Register */
#define NAND_ADDR                       NAND_REG(0x18)
