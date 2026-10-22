/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "lib/macros.h"


#define DPC0_BASE (0xC0003000)
#define DPC1_BSSE (0xC0003400)

#define DPC_REG(x) (x)

/* Video Encoder Control A Register - 16-Bit - DPC1 Only */
#define DPC_VENC_CTRLA                          DPC_REG(0x02)

/* Video Encoder Control B Register - 16-Bit - DPC1 Only */
#define DPC_VENC_CTRLB                          DPC_REG(0x04)

/* Video Encoder SCH Phase Control Register - 16-Bit - DPC1 Only */
#define DPC_VENC_SCH                            DPC_REG(0x08)

/* Video Encoder Hue Phase Control Reigster - 16-Bit - DPC1 Only */
#define DPC_VENC_HUE                            DPC_REG(0x0A)

/* Video Encoder Chroma Saturation Control Register - 16-Bit - DPC1 Only */
#define DPC_VENC_SAT                            DPC_REG(0x0C)

/* Video Encoder Luma Gain Control Register - 16-Bit - DPC1 Only */
#define DPC_VENC_CRT                            DPC_REG(0x1E)

/* Video Encoder Luma Offset Control Register - 16-Bit - DPC1 Only */
#define DPC_VENC_BRT                            DPC_REG(0x10)

/* Video Encoder Color Burst Frequency Adjustment High Register - 16-Bit - DPC1 Only */
#define DPC_VENC_FSCADJH                        DPC_REG(0x12)

/* Video Encoder Color Burst Frequency Adjustment Low Register - 16-Bit - DPC1 Only */
#define DPC_VENC_FSCADJL                        DPC_REG(0x14)

/* Video Encoder DAC Output Select Register - 16-Bit - DPC1 Only */
#define DPC_VENC_DACSEL                         DPC_REG(0x20)

/* Video Encoder Timing Configuration Register - 16-Bit - DPC1 Only */
#define DPC_VENC_ICNTL                          DPC_REG(0x40)

/* Video Encoder Horizontal & Vertical Sync Register - 16-Bit - DPC1 Only */
#define DPC_VENC_HSVSO                          DPC_REG(0x48)

/* Video Encoder Horizontal Sync Start Register - 16-Bit - DPC1 Only */
#define DPC_VENC_HSOS                           DPC_REG(0x4A)

/* Video Encoder Horizontal Sync End Register - 16-Bit - DPC1 Only */
#define DPC_VENC_HSOE                           DPC_REG(0x4C)

/* Video Encoder Vertical Sync Start Register - 16-Bit - DPC1 Only */
#define DPC_VENC_VSOS                           DPC_REG(0x4E)

/* Video Encoder Vertical Sync End Register - 16-Bit - DPC1 Only */
#define DPC_VENC_VSOE                           DPC_REG(0x50)

/* Horizontal Total Length Register - 16-Bit */
#define DPC_HTOTAL                              DPC_REG(0x7C)

/* Horizontal Sync Width Register - 16-Bit */
#define DPC_HSWIDTH                             DPC_REG(0x7E)

/* Horizontal Active Video Start Register - 16-Bit */
#define DPC_HASTART                             DPC_REG(0x80)

/* Horizontal Active Video End Register - 16-Bit */
#define DPC_HAEND                               DPC_REG(0x82)

/* Vertical Total Length Register - 16-Bit */
#define DPC_VTOTAL                              DPC_REG(0x84)

/* Vertical Sync Width Register - 16-Bit */
#define DPC_VSWIDTH                             DPC_REG(0x86)

/* Vertical Active Video Start Register - 16-Bit */
#define DPC_VASTART                             DPC_REG(0x88)

/* Vertical Active Video End Register - 16-Bit */
#define DPC_VAEND                               DPC_REG(0x8A)

/* Control 0 Register - 16-Bit */
#define DPC_CTRL0                               DPC_REG(0x8C)
    #define DPC_CTRL0_ENB                       BIT(15)
    #define DPC_CTRL0_ENCMODE                   BIT(14)
    #define DPC_CTRL0_ENCRST                    BIT(13)
    #define DPC_CTRL0_RGBMODE                   BIT(12)
    #define DPC_CTRL0_INTENB                    BIT(11)
    #define DPC_CTRL0_INTPEND                   BIT(10)
    #define DPC_CTRL0_SCANMODE                  BIT(9)
    #define DPC_CTRL0_SEAVENB                   BIT(8)
    #define DPC_CTRL0_DELAYRGB_MASK             GENMASK(7, 4)
    #define DPC_CTRL0_DELAYRGB(x)               ((x) << 4)
    #define DPC_CTRL0_POLFIELD                  BIT(2)
    #define DPC_CTRL0_POLVSYNC                  BIT(1)
    #define DPC_CTRL0_POLHSYNC                  BIT(0)

/* Control 1 Register - 16-Bit */
#define DPC_CTRL1                               DPC_REG(0x8E)
    #define DPC_CTRL1_SWAPRB                    BIT(15)
    #define DPC_CTRL1_YCRANAGE                  BIT(13)
    #define DPC_CTRL1_FORMAT_MASK               GENMASK(11, 8)
    #define DPC_CTRL1_FORMAT_RGB555             (0 << 8)
    #define DPC_CTRL1_FORMAT_RGB565             (1 << 8)
    #define DPC_CTRL1_FORMAT_RBG666             (2 << 8)
    #define DPC_CTRL1_FORMAT_RGB888             (3 << 8)
    #define DPC_CTRL1_FORMAT_MRGB555A           (4 << 8)
    #define DPC_CTRL1_FORMAT_MRGB555B           (5 << 8)
    #define DPC_CTRL1_FORMAT_MRGB565            (6 << 8)
    #define DPC_CTRL1_FORMAT_MRGB666            (7 << 8)
    #define DPC_CTRL1_FORMAT_MRGB888A           (8 << 8)
    #define DPC_CTRL1_FORMAT_MRGB888B           (9 << 8)
    #define DPC_CTRL1_FORMAT_BT656              (10 << 8)
    #define DPC_CTRL1_FORMAT_BT601A             (12 << 8)
    #define DPC_CTRL1_FORMAT_BT601B             (13 << 8)
    #define DPC_CTRL1_FORMAT_STN4096            (1 << 8)
    #define DPC_CTRL1_FORMAT_STN16              (3 << 8)
    #define DPC_CTRL1_YCORDER_CRYCBY            (1 << 6)
    #define DPC_CTRL1_BDITHER_MASK              GENMASK(5, 4)
    #define DPC_CTRL1_BDITHER_BYPASS            (0 << 4)
    #define DPC_CTRL1_BDITHER_4BIT              (1 << 4)
    #define DPC_CTRL1_BDITHER_5BIT              (2 << 4)
    #define DPC_CTRL1_BDITHER_6BIT              (3 << 4)
    #define DPC_CTRL1_GDITHER_MASK              GENMASK(3, 2)
    #define DPC_CTRL1_GDITHER_BYPASS            (0 << 2)
    #define DPC_CTRL1_GDITHER_4BIT              (1 << 2)
    #define DPC_CTRL1_GDITHER_5BIT              (2 << 2)
    #define DPC_CTRL1_GDITHER_6BIT              (3 << 2)
    #define DPC_CTRL1_RDITHER_MASK              GENMASK(1, 0)
    #define DPC_CTRL1_RDITHER_BYPASS            (0 << 0)
    #define DPC_CTRL1_RDITHER_4BIT              (1 << 0)
    #define DPC_CTRL1_RDITHER_5BIT              (2 << 0)
    #define DPC_CTRL1_RDITHER_6BIT              (3 << 0)

/* Even Field Vertical Total Length Register - 16-Bit */
#define DPC_EVTOTAL                             DPC_REG(0x90)

/* Even Field Vertical Sync Width Register - 16-Bit */
#define DPC_EVSWIDTH                            DPC_REG(0x92)

/* Even Field Vertical Active Video Start Register - 16-Bit */
#define DPC_EVASTART                            DPC_REG(0x94)

/* Even Field Vertical Active Video End Register - 16-Bit */
#define DPC_EVAEND                              DPC_REG(0x96)

/* Control 2 Register - 16-Bit */
#define DPC_CTRL2                               DPC_REG(0x98)
    #define DPC_CTRL2_CL2CYC_MASK               GENMASK(15, 12)
    #define DPC_CTRL2_CL2CYC(x)                 ((x) << 12)
    #define DPC_CTRL2_STNLCDBITWIDTH_8BIT       BIT(9)
    #define DPC_CTRL2_LCDTYPE_STN               BIT(8)
    #define DPC_CTRL2_PADCLK_INV                BIT(1)
    #define DPC_CTRL2_PADCLK_VCLK2              BIT(0)

/* Vertical Sync End Offset Register - 16-Bit */
#define DPC_VSEOFFSET                           DPC_REG(0x9A)

/* Vertical Sync Start Offset Register - 16-Bit */
#define DPC_VSSOFFSET                           DPC_REG(0x9C)

/* Even Field Vertical Sync End Offset Register - 16-Bit */
#define DPC_EVSEOFFSET                          DPC_REG(0x9E)

/* Even Field Vertical Sync Start Offset Register - 16-Bit */
#define DPC_EVSSOFFSET                          DPC_REG(0xA0)

/* Delay 0 Register - 16-Bit - DPC0 Only */
#define DPC_UDELAY0                             DPC_REG(0xA2)
    #define DPC_UDELAY0_DELAYDE_MASK            GENMASK(11, 8)
    #define DPC_UDELAY0_DELAYDE(x)              ((x) << 8)
    #define DPC_UDELAY0_DELAYVS_MASK            GENMASK(7, 4)
    #define DPC_UDELAY0_DELAYVS(x)              ((x) << 4)
    #define DPC_UDELAY0_DELAYHS_MASK            GENMASK(3, 0)
    #define DPC_UDELAY0_DELAYHS(x)              ((x) << 0)

/* Upscale Control Register 0 - 16-Bit - DPC1 Only */
#define DPC_UPSCALCON0                          DPC_REG(0xA4)
    #define DPC_UPSCALECON0_UPSCALEL_MASK       GENMASK(15, 8)
    #define DPC_UPSCALECON0_UPSCALEL(x)         ((x) << 8)
    #define DPC_UPSCALECON0_UPSCALERENB         BIT(0)

/* Upscale Control Register 1 - 16-Bit - DPC1 Only */
#define DPC_UPSCALCON1                          DPC_REG(0xA6)
    #define DPC_UPSCALECON1_UPSCALEH_MASK       GENMASK(14, 0)
    #define DPC_UPSCALECON1_UPSCALEH(x)         ((x) << 0)

/* Upscale Control Register 2 - 16-Bit - DPC1 Only */
#define DPC_UPSCALECON2                         DPC_REG(0xA8)

/* Sync Random Number Generator Control Register 0 - 16-Bit - DPC0 Only */
#define DPC_RNUMGENCON0                         DPC_REG(0xAA)

/* Random Number Generator Control Register 1 - 16-Bit - DPC0 Only */
#define DPC_RNUMGENCON1                         DPC_REG(0xAC)

/* Random Number Generator Control Register 2 - 16-Bit - DPC0 Only */
#define DPC_RNUMGENCON2                         DPC_REG(0xAE)
    #define DPC_RNUMGENCON2_RNUMBGENENB         BIT(12)
    #define DPC_RNUMGENCON2_RNCONVALUE1_MASK    GENMASK(7, 0)
    #define DPC_RNUMGENCON2_RNCONVALUE1(x)      ((x) << 0)

/* Frame Dither Table Address Register - 16-Bit - DPC0 Only */
#define DPC_FDTADDR                             DPC_REG(0xB0)

/* Frame Red Dither Table Value Register - 16-Bit - DPC0 Only */
#define DPC_FRDITHERVALUE                       DPC_REG(0xB2)

/* Frame Green Dither Table Value Register - 16-Bit - DPC0 Only */
#define DPC_FGDITHERVALUE                       DPC_REG(0xB4)

/* Frame Blue Dither Table Value Register - 16-Bit - DPC0 Only */
#define DPC_FBDITHERVALUE                       DPC_REG(0xB6)

/* Clock Generation Enable Register - 32-Bit */
#define DPC_CLKENB                              DPC_REG(0x1C0)
#define DPC_CLKENB_PCLKMODE                 BIT(3)
#define DPC_CLKENB_CLKGENENB                BIT(2)

/* Clock Generation Control 0 Register - 32-Bit */
#define DPC_CLKGEN0                             DPC_REG(0x1C4)
    #define DPC_CLKGEN0_OUTCLKENB               BIT(15)
    #define DPC_CLKGEN0_OUTCLKDELAY0_MASK       GENMASK(14, 12)
    #define DPC_CLKGEN0_OUTCLKDELAY0_0NS        (0 << 12)
    #define DPC_CLKGEN0_OUTCLKDELAY0_0_5NS      (1 << 12)
    #define DPC_CLKGEN0_OUTCLKDELAY0_1NS        (2 << 12)
    #define DPC_CLKGEN0_OUTCLKDELAY0_1_5NS      (3 << 12)
    #define DPC_CLKGEN0_OUTCLKDELAY0_2NS        (4 << 12)
    #define DPC_CLKGEN0_OUTCLKDELAY0_2_5NS      (5 << 12)
    #define DPC_CLKGEN0_OUTCLKDELAY0_3NS        (6 << 12)
    #define DPC_CLKGEN0_OUTCLKDELAY0_3_5NS      (7 << 12)
    #define DPC_CLKGEN0_CLKDIV0_MASK            GENMASK(9, 4)
    #define DPC_CLKGEN0_CLKDIV0(x)              ((x) << 4)
    #define DPC_CLKGEN0_CLKSRCSEL_MASK          GENMASK(3, 1)
    #define DPC_CLKGEN0_CLKSRCSEL_PLL0          (0 << 1)
    #define DPC_CLKGEN0_CLKSRCSEL_PLL1          (1 << 1)
    #define DPC_CLKGEN0_CLKSRCSEL_XTI           (5 << 1)
    #define DPC_CLKGEN0_OUTCLKINV0              BIT(0)

/* Clock Generation Control 1 Register - 32-Bit */
#define DPC_CLKGEN1                             DPC_REG(0x1C8)
    #define DPC_CLKGEN1_OUTCLKDELAY1_MASK       GENMASK(14, 12)
    #define DPC_CLKGEN1_OUTCLKDELAY1_0NS        (0 << 12)
    #define DPC_CLKGEN1_OUTCLKDELAY1_0_5NS      (1 << 12)
    #define DPC_CLKGEN1_OUTCLKDELAY1_1NS        (2 << 12)
    #define DPC_CLKGEN1_OUTCLKDELAY1_1_5NS      (3 << 12)
    #define DPC_CLKGEN1_OUTCLKDELAY1_2NS        (4 << 12)
    #define DPC_CLKGEN1_OUTCLKDELAY1_2_5NS      (5 << 12)
    #define DPC_CLKGEN1_OUTCLKDELAY1_3NS        (6 << 12)
    #define DPC_CLKGEN1_OUTCLKDELAY1_3_5NS      (7 << 12)
    #define DPC_CLKGEN1_CLKDIV1_MASK            GENMASK(9, 4)
    #define DPC_CLKGEN1_CLKDIV1(x)              ((x) << 4)
    #define DPC_CLKGEN1_CLKSRCSEL_MASK          GENMASK(3, 1)
    #define DPC_CLKGEN1_CLKSRCSEL_PLL0          (0 << 1)
    #define DPC_CLKGEN1_CLKSRCSEL_PLL1          (1 << 1)
    #define DPC_CLKGEN1_CLKSRCSEL_XTI           (5 << 1)
    #define DPC_CLKGEN1_CLKSRCSEL_CLKGEN0       (7 << 1)
    #define DPC_CLKGEN1_OUTCLKINV1              BIT(0)
