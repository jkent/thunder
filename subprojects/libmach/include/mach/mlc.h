/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "lib/macros.h"


#define MLC0_BASE (0xC0004000)
#define MLC1_BASE (0xC0004400)

#define MLC_REG(x) (x)

/* Top Control Register */
#define MLC_CONTROLT                            MLC_REG(0x00)
    #define MLC_CONTROLT_PIXELBUFFER_PWD        BIT(11)
    #define MLC_CONTROLT_PIXELBUFFER_SLD        BIT(10)
    #define MLC_CONTROLT_PRIORITY_MASK          GENMASK(9, 8)
    #define MLC_CONTROLT_PRIORITY(x)            ((x) << 8)
    #define MLC_CONTROLT_DIRTYFLAG              BIT(3)
    #define MLC_CONTROLT_MLCENB                 BIT(1)
    #define MLC_CONTROLT_FIELDENB               BIT(0)

/* Screen Size Register */
#define MLC_SCREENSIZE                          MLC_REG(0x04)
    #define MLC_SCREENSIZE_HEIGHT(x)            ((x) << 16)
    #define MLC_SCREENSIZE_WIDTH(x)             ((x) << 0)

/* Background Color Register */
#define MLC_BGCOLOR                             MLC_REG(0x08)

/* Layer 0 Left Right Register */
#define MLC_LEFTRIGHT0                          MLC_REG(0x0C)
    #define MLC_LEFTRIGHT0_LEFT(x)              ((x) << 16)
    #define MLC_LEFTRIGHT0_RIGHT(x)             ((x) << 0)

/* Layer 0 Top Bottom Register */
#define MLC_TOPBOTTOM0                          MLC_REG(0x10)
    #define MLC_TOPBOTTOM0_TOP(x)               ((x) << 16)
    #define MLC_TOPBOTTOM0_BOTTOM(x)            ((x) << 0)

/* Layer 0 Invalid Area 0 Left Right Register */
#define MLC_INVLEFTRIGHT0_0                     MLC_REG(0x14)
    #define MLC_INVLEFTRIGHT0_0_INVALIDENB0     BIT(28)
    #define MLC_INVLEFTRIGHT0_0_LEFT(x)         ((x) << 16)
    #define MLC_INVLEFTRIGHT0_0_RIGHT(x)        ((x) << 0)

/* Layer 0 Invalid Area 0 Top Bottom Register */
#define MLC_INVTOPBOTTOM0_0                     MLC_REG(0x18)
    #define MLC_INVTOPBOTTOM0_0_TOP(x)          ((x) << 16)
    #define MLC_INVTOPBOTTOM0_0_BOTTOM(x)       ((x) << 0)

/* Layer 0 Invalid Area 1 Left Right Register */
#define MLC_INVLEFTRIGHT0_1                     MLC_REG(0x1C)
    #define MLC_INVLEFTRIGHT0_1_INVALIDENB0     BIT(28)
    #define MLC_INVLEFTRIGHT0_1_LEFT(x)         ((x) << 16)
    #define MLC_INVLEFTRIGHT0_1_RIGHT(x)        ((x) << 0)

/* Layer 0 Invalid Area 1 Top Bottom Register */
#define MLC_INVTOPBOTTOM0_1                     MLC_REG(0x20)
    #define MLC_INVTOPBOTTOM0_1_TOP(x)          ((x) << 16)
    #define MLC_INVTOPBOTTOM0_1_BOTTOM(x)       ((x) << 0)

/* Layer 0 Control Register */
#define MLC_CONTROL0                            MLC_REG(0x24)
    #define MLC_CONTROL0_FORMAT_MASK            GENMASK(31, 16)
    #define MLC_CONTROL0_FORMAT_R5G6B5          (0x4432 << 16)
    #define MLC_CONTROL0_FORMAT_B5G6R5          (0xC432 << 16)
    #define MLC_CONTROL0_FORMAT_X1R5G5B5        (0x4342 << 16)
    #define MLC_CONTROL0_FORMAT_X1B5G5R5        (0xC342 << 16)
    #define MLC_CONTROL0_FORMAT_X4R4G4B4        (0x4211 << 16)
    #define MLC_CONTROL0_FORMAT_X4B4G4R4        (0xC211 << 16)
    #define MLC_CONTROL0_FORMAT_X8R3G3B2        (0x4120 << 16)
    #define MLC_CONTROL0_FORMAT_X8B3G3R2        (0xC120 << 16)
    #define MLC_CONTROL0_FORMAT_A1R5G5B5        (0x3342 << 16)
    #define MLC_CONTROL0_FORMAT_A1B5G5R5        (0xB342 << 16)
    #define MLC_CONTROL0_FORMAT_A4R4G4B4        (0x2211 << 16)
    #define MLC_CONTROL0_FORMAT_A4B4G4R4        (0xA211 << 16)
    #define MLC_CONTROL0_FORMAT_A8R3G3B2        (0x1120 << 16)
    #define MLC_CONTROL0_FORMAT_A8B3G3R2        (0x9120 << 16)
    #define MLC_CONTROL0_FORMAT_R8G8B8          (0x4653 << 16)
    #define MLC_CONTROL0_FORMAT_B8G8R8          (0xC653 << 16)
    #define MLC_CONTROL0_FORMAT_X8R8G8B8        (0x4653 << 16)
    #define MLC_CONTROL0_FORMAT_X8B8G8R8        (0xC653 << 16)
    #define MLC_CONTROL0_FORMAT_A8R8G8B8        (0x0653 << 16)
    #define MLC_CONTROL0_FORMAT_A8B8G8R8        (0x8653 << 16)
    #define MLC_CONTROL0_FORMAT_PTR5G6B5        (0x443A << 16)
    #define MLC_CONTROL0_PALETTEPWD             BIT(15)
    #define MLC_CONTROL0_PALETTESLD             BIT(14)
    #define MLC_CONTROL0_LOCKSIZE_MASK          GENMASK(13, 12)
    #define MLC_CONTROL0_LOCKSIZE_4             (0 << 12)
    #define MLC_CONTROL0_LOCKSIZE_8             (1 << 12)
    #define MLC_CONTROL0_LOCKSIZE_16            (2 << 12)
    #define MLC_CONTROL0_LAYERENB               BIT(5)
    #define MLC_CONTROL0_DIRTYFLAG              BIT(4)
    #define MLC_CONTROL0_BLENDENB               BIT(2)
    #define MLC_CONTROL0_INVENB                 BIT(1)
    #define MLC_CONTROL0_TPENB                  BIT(0)

/* Layer 0 Horizontal Stride Register */
#define MLC_HSTRIDE0                            MLC_REG(0x28)

/* Layer 0 Vertical Stride Register */
#define MLC_VSTRIDE0                            MLC_REG(0x2C)

/* Layer 0 Transparency Color Register */
#define MLC_TPCOLOR0                            MLC_REG(0x30)
    #define MLC_TPCOLOR0_ALPHA(x)               ((x) << 28)
    #define MLC_TPCOLOR0_TPCOLOR(x)             ((x) << 0)

/* Layer 0 Inversion Color Register */
#define MLC_INVCOLOR0                           MLC_REG(0x34)

/* Layer 0 Base Address Register */
#define MLC_ADDRESS0                            MLC_REG(0x38)

/* Layer 0 Palette Address Register */
#define MLC_PALETTE0                            MLC_REG(0x3C)
    #define MLC_PALETTE0_PALETTEADDR(x)         ((x) << 24)
    #define MLC_PALETTE0_PALLETEDATA(x)         ((x) << 0)

/* Layer 1 Left Right Register */
#define MLC_LEFTRIGHT1                          MLC_REG(0x40)
    #define MLC_LEFTRIGHT1_LEFT(x)              ((x) << 16)
    #define MLC_LEFTRIGHT1_RIGHT(x)             ((x) << 0)

/* Layer 1 Top Bottom Register */
#define MLC_TOPBOTTOM1                          MLC_REG(0x44)
    #define MLC_TOPBOTTOM1_TOP(x)               ((x) << 16)
    #define MLC_TOPBOTTOM1_BOTTOM(x)            ((x) << 0)

/* Layer 1 Invalid Area 0 Left Right Register */
#define MLC_INVLEFTRIGHT1_0                     MLC_REG(0x48)
    #define MLC_INVLEFTRIGHT1_0_INVALIDENB0     BIT(28)
    #define MLC_INVLEFTRIGHT1_0_LEFT(x)         ((x) << 16)
    #define MLC_INVLEFTRIGHT1_0_RIGHT(x)        ((x) << 0)

/* Layer 1 Invalid Area 0 Top Bottom Register */
#define MLC_INVTOPBOTTOM1_0                     MLC_REG(0x4C)
    #define MLC_INVTOPBOTTOM1_0_TOP(x)          ((x) << 16)
    #define MLC_INVTOPBOTTOM1_0_BOTTOM(x)       ((x) << 0)

/* Layer 1 Invalid Area 1 Left Right Register */
#define MLC_INVLEFTRIGHT1_1                     MLC_REG(0x50)
    #define MLC_INVLEFTRIGHT1_1_INVALIDENB0     BIT(28)
    #define MLC_INVLEFTRIGHT1_1_LEFT(x)         ((x) << 16)
    #define MLC_INVLEFTRIGHT1_1_RIGHT(x)        ((x) << 0)

/* Layer 1 Invalid Area 1 Top Bottom Register */
#define MLC_INVTOPBOTTOM1_1                     MLC_REG(0x54)
    #define MLC_INVTOPBOTTOM1_1_TOP(x)          ((x) << 16)
    #define MLC_INVTOPBOTTOM1_1_BOTTOM(x)       ((x) << 0)

/* Layer 1 Control Register */
#define MLC_CONTROL1                            MLC_REG(0x58)
    #define MLC_CONTROL1_FORMAT_MASK            GENMASK(31, 16)
    #define MLC_CONTROL1_FORMAT_R5G6B5          (0x4432 << 16)
    #define MLC_CONTROL1_FORMAT_B5G6R5          (0xC432 << 16)
    #define MLC_CONTROL1_FORMAT_X1R5G5B5        (0x4342 << 16)
    #define MLC_CONTROL1_FORMAT_X1B5G5R5        (0xC342 << 16)
    #define MLC_CONTROL1_FORMAT_X4R4G4B4        (0x4211 << 16)
    #define MLC_CONTROL1_FORMAT_X4B4G4R4        (0xC211 << 16)
    #define MLC_CONTROL1_FORMAT_X8R3G3B2        (0x4120 << 16)
    #define MLC_CONTROL1_FORMAT_X8B3G3R2        (0xC120 << 16)
    #define MLC_CONTROL1_FORMAT_A1R5G5B5        (0x3342 << 16)
    #define MLC_CONTROL1_FORMAT_A1B5G5R5        (0xB342 << 16)
    #define MLC_CONTROL1_FORMAT_A4R4G4B4        (0x2211 << 16)
    #define MLC_CONTROL1_FORMAT_A4B4G4R4        (0xA211 << 16)
    #define MLC_CONTROL1_FORMAT_A8R3G3B2        (0x1120 << 16)
    #define MLC_CONTROL1_FORMAT_A8B3G3R2        (0x9120 << 16)
    #define MLC_CONTROL1_FORMAT_R8G8B8          (0x4653 << 16)
    #define MLC_CONTROL1_FORMAT_B8G8R8          (0xC653 << 16)
    #define MLC_CONTROL1_FORMAT_X8R8G8B8        (0x4653 << 16)
    #define MLC_CONTROL1_FORMAT_X8B8G8R8        (0xC653 << 16)
    #define MLC_CONTROL1_FORMAT_A8R8G8B8        (0x0653 << 16)
    #define MLC_CONTROL1_FORMAT_A8B8G8R8        (0x8653 << 16)
    #define MLC_CONTROL1_FORMAT_PTR5G6B5        (0x443A << 16)
    #define MLC_CONTROL1_PALETTEPWD             BIT(15)
    #define MLC_CONTROL1_PALETTESLD             BIT(14)
    #define MLC_CONTROL1_LOCKSIZE_MASK          GENMASK(13, 12)
    #define MLC_CONTROL1_LOCKSIZE_4             (0 << 12)
    #define MLC_CONTROL1_LOCKSIZE_8             (1 << 12)
    #define MLC_CONTROL1_LOCKSIZE_16            (2 << 12)
    #define MLC_CONTROL1_LAYERENB               BIT(5)
    #define MLC_CONTROL1_DIRTYFLAG              BIT(4)
    #define MLC_CONTROL1_BLENDENB               BIT(2)
    #define MLC_CONTROL1_INVENB                 BIT(1)
    #define MLC_CONTROL1_TPENB                  BIT(0)

/* Layer 1 Horizontal Stride Register */
#define MLC_HSTRIDE1                            MLC_REG(0x5C)

/* Layer 1 Vertical Stride Register */
#define MLC_VSTRIDE1                            MLC_REG(0x60)

/* Layer 1 Transparency Color Register */
#define MLC_TPCOLOR1                            MLC_REG(0x64)
    #define MLC_TPCOLOR1_ALPHA(x)               ((x) << 28)
    #define MLC_TPCOLOR1_TPCOLOR(x)             ((x) << 0)

/* Layer 1 Inversion Color Register */
#define MLC_INVCOLOR1                           MLC_REG(0x68)

/* Layer 1 Base Address Register */
#define MLC_ADDRESS1                            MLC_REG(0x6C)

/* Layer 1 Palette Address Register */
#define MLC_PALETTE1                            MLC_REG(0x70)
    #define MLC_PALETTE1_PALETTEADDR            ((x) << 24)
    #define MLC_PALETTE1_PALLETEDATA            ((x) << 0)

/* Layer 2 Left Right Register */
#define MLC_LEFTRIGHT2                          MLC_REG(0x74)
    #define MLC_LEFTRIGHT2_LEFT(x)              ((x) << 16)
    #define MLC_LEFTRIGHT2_RIGHT(x)             ((x) << 0)

/* Layer 2 Top Bottom Register */
#define MLC_TOPBOTTOM2                          MLC_REG(0x78)
    #define MLC_TOPBOTTOM2_TOP(x)               ((x) << 16)
    #define MLC_TOPBOTTOM2_BOTTOM(x)            ((x) << 0)

/* Layer 2 Control Register */
#define MLC_CONTROL2                            MLC_REG(0x7C)
    #define MLC_CONTROL2_LINEBUFFER_PWD         BIT(15)
    #define MLC_CONTROL2_LINEBUFFER_SLD         BIT(14)
    #define MLC_CONTROL2_LAYERENB               BIT(5)
    #define MLC_CONTROL2_DIRTYFLAG              BIT(4)
    #define MLC_CONTROL2_BLENDENB               BIT(2)

/* Layer 2 Vertical Stride Register */
#define MLC_VSTRIDE2                            MLC_REG(0x80)

/* Layer 2 Transparency Color Register */
#define MLC_TPCOLOR2                            MLC_REG(0x84)
    #define MLC_TPCOLOR2_ALPHA(x)               ((x) << 28)

/* Layer 2 Base Address Register */
#define MLC_ADDRESS2                            MLC_REG(0x8C)

/* Layer 2 CB Base Address Register */
#define MLC_ADDRESSCB                           MLC_REG(0x90)

/* Layer 2 CR Base Address Regsiter */
#define MLC_ADDRESSCR                           MLC_REG(0x94)

/* Layer 2 CB Vertical Stride Regsiter */
#define MLC_VSTRIDECB                           MLC_REG(0x98)

/* Layer 2 CR Vertical Stride Register */
#define MLC_VSTRIDECR                           MLC_REG(0x9C)

/* Layer 2 Horizontal Scale Register */
#define MLC_HSCALE                              MLC_REG(0xA0)
    #define MLC_HSCALE_HFILTERENB               BIT(28)
    #define MLC_HSCALE_HSCALE(x)                ((x) << 0)

/* Layer 2 Vertical Scale Register */
#define MLC_VSCALE                              MLC_REG(0xA4)
    #define MLC_VSCALE_VFILTERENB               BIT(28)
    #define MLC_VSCALE_VSCALE(x)                ((x) << 0)

/* Layer 2 Luminance Enhancement Control Register */
#define MLC_CLUENH                              MLC_REG(0xA8)
    #define MLC_CLUENH_BRIGHTNESS_MASK          GENMASK(15, 8)
    #define MLC_CLUENH_BRIGHTNESS(x)            ((x) << 8)
    #define MLC_CLUENH_CONTRAST_MASK            GENMASK(2, 0)
    #define MLC_CLUENH_CONTRAST(x)              ((x) << 0)

/* Layer 2 Chrominance Enhancement Control 0 Register */
#define MLC_CHENH0                              MLC_REG(0xAC)
    #define MLC_CHENH0_HUECR1B(x)               ((x) << 24)
    #define MLC_CHENH0_HUECR1A(x)               ((x) << 24)
    #define MLC_CHENH0_HUECB1B(x)               ((x) << 24)
    #define MLC_CHENH0_HUECB1A(x)               ((x) << 24)

/* Layer 2 Chrominance Enhancement Control 1 Register */
#define MLC_CHENH1                              MLC_REG(0xB0)
    #define MLC_CHENH1_HUECR2B(x)               ((x) << 24)
    #define MLC_CHENH1_HUECR2A(x)               ((x) << 24)
    #define MLC_CHENH1_HUECB2B(x)               ((x) << 24)
    #define MLC_CHENH1_HUECB2A(x)               ((x) << 24)

/* Layer 2 Chrominance Enhancement Control 2 Register */
#define MLC_CHENH2                              MLC_REG(0xB4)
    #define MLC_CHENH2_HUECR3B(x)               ((x) << 24)
    #define MLC_CHENH2_HUECR3A(x)               ((x) << 24)
    #define MLC_CHENH2_HUECB3B(x)               ((x) << 24)
    #define MLC_CHENH2_HUECB3A(x)               ((x) << 24)

/* Layer 2 Chrominance Enhancement Control 3 Register */
#define MLC_CHENH3                              MLC_REG(0xB8)
    #define MLC_CHENH3_HUECR4B(x)               ((x) << 24)
    #define MLC_CHENH3_HUECR4A(x)               ((x) << 24)
    #define MLC_CHENH3_HUECB4B(x)               ((x) << 24)
    #define MLC_CHENH3_HUECB4A(x)               ((x) << 24)

/* Clock Generation Enable Register */
#define MLC_CLKENB                              MLC_REG(0x3C0)
    #define MLC_CLKENB_PCLKMODE                 BIT(3)
    #define MLC_CLKENB_BCLKMODE_MASK            GENMASK(1, 0)
    #define MLC_CLKENB_BCLKMODE_DISABLED        (0 << 0)
    #define MLC_CLKENB_BCLKMODE_DYNAMIC         (2 << 0)
    #define MLC_CLKENB_BCLKMODE_ALWAYS          (3 << 0)
