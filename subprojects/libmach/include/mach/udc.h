/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "lib/macros.h"


#define UDC_MAX_ENDPOINT_COUNT 3

#define UDC_BASE 0xC0018000
#define UDC_REG(x) (x)

/* 16-bit registers */

/* Endpoint index register */
#define UDC_IR                          UDC_REG(0x00)

/* Endpoint interrupt register (per-bit) */
#define UDC_EIR                         UDC_REG(0x02)

/* Endpoint interrupt enable register (per-bit) */
#define UDC_EIER                        UDC_REG(0x04)

/* Function address register */
#define UDC_FAR                         UDC_REG(0x06)

/* Frame number register */
#define UDC_FNR                         UDC_REG(0x08)
    #define UDC_FNR_FRMTIMELOCK         BIT(14)
    #define UDC_FNR_SM                  BIT(13)
    #define UDC_FNR_FN(x)               (x & 0x7FF)

/* Endpoint direction register (per-bit, 0=OUT) */
#define UDC_EDR                         UDC_REG(0x0A)

/* Test register */
#define UDC_TR                          UDC_REG(0x0C)
    #define UDC_TR_VBUS                 BIT(15)
    #define UDC_TR_EUERR                BIT(13)
    #define UDC_TR_PERR                 BIT(12)
    #define UDC_TR_FDWR                 BIT(11)
    #define UDC_TR_SPDSEL_MASK          (3 << 6)
    #define UDC_TR_SPDSEL_NORMAL        (0 << 6)
    #define UDC_TR_SPDSEL_HS            (1 << 6)
    #define UDC_TR_SPDSEL_FS            (2 << 6)
    #define UDC_TR_TMD                  BIT(4)
    #define UDC_TR_TPS                  BIT(3)
    #define UDC_TR_TKS                  BIT(2)
    #define UDC_TR_TJS                  BIT(1)
    #define UDC_TR_TSNS                 BIT(0)

/* System status register */
#define UDC_SSR                         UDC_REG(0x0E)
    #define UDC_SSR_BAERR               BIT(15)
    #define UDC_SSR_TMERR               BIT(14)
    #define UDC_SSR_BSERR               BIT(13)
    #define UDC_SSR_TCERR               BIT(12)
    #define UDC_SSR_DCERR               BIT(11)
    #define UDC_SSR_EOERR               BIT(10)
    #define UDC_SSR_VBUSOFF             BIT(9)
    #define UDC_SSR_VBUSON              BIT(8)
    #define UDC_SSR_TBM                 BIT(7)
    #define UDC_SSR_DP                  BIT(6)
    #define UDC_SSR_DM                  BIT(5)
    #define UDC_SSR_HSP                 BIT(4)
    #define UDC_SSR_SDE                 BIT(3)
    #define UDC_SSR_HFRM                BIT(2)
    #define UDC_SSR_HFSUSP              BIT(1)
    #define UDC_SSR_HFRES               BIT(0)

/* System control register */
#define UDC_SCR                         UDC_REG(0x10)
    #define UDC_SCR_DTZIEN              BIT(14)
    #define UDC_SCR_DIEN                BIT(12)
    #define UDC_SCR_VBUSOFFEN           BIT(11)
    #define UDC_SCR_VBUSONEN            BIT(10)
    #define UDC_SCR_RWDE                BIT(9)
    #define UDC_SCR_EIE                 BIT(8)
    #define UDC_SCR_BIS                 BIT(7)
    #define UDC_SCR_SPDEN               BIT(6)
    #define UDC_SCR_RRDE                BIT(5)
    #define UDC_SCR_IPS                 BIT(4)
    #define UDC_SCR_SPDC                BIT(3)
    #define UDC_SCR_MFRM                BIT(2)
    #define UDC_SCR_HSUSPE              BIT(1)
    #define UDC_SCR_HRESE               BIT(0)

/* Endpoint 0 status register */
#define UDC_EP0SR                       UDC_REG(0x12)
    #define UDC_EP0SR_LWO               BIT(6)
    #define UDC_EP0SR_SHT               BIT(4)
    #define UDC_EP0SR_TST               BIT(1)  /* IN */
    #define UDC_EP0SR_RSR               BIT(0)  /* OUT */

/* Endpoint 0 control register */
#define UDC_EP0CR                       UDC_REG(0x14)
    #define UDC_EP0CR_TTE               BIT(3)
    #define UDC_EP0CR_TTS               BIT(2)
    #define UDC_EP0CR_ESS               BIT(1)
    #define UDC_EP0CR_TZLS              BIT(0)

/* Endpoint status register */
#define UDC_ESR                         UDC_REG(0x16)
    #define UDC_ESR_FUDR                BIT(15)
    #define UDC_ESR_FOVF                BIT(14)
    #define UDC_ESR_FPID                BIT(11)
    #define UDC_ESR_OSD                 BIT(10)
    #define UDC_ESR_DTCZ                BIT(9)
    #define UDC_ESR_SPT                 BIT(8)
    #define UDC_ESR_DOM                 BIT(7)
    #define UDC_ESR_FFS                 BIT(6)
    #define UDC_ESR_FSC                 BIT(5)
    #define UDC_ESR_LWO                 BIT(4)
    #define UDC_ESR_PSIF(x)             ((x >> 2) & 3)
    #define UDC_ESR_TPS                 BIT(1) // IN success
    #define UDC_ESR_RPS                 BIT(0) // OUT success

/* Endpoint control register */
#define UDC_ECR                         UDC_REG(0x18)
    #define UDC_ECR_SRE                 BIT(15)
    #define UDC_ECR_INPKTHLD            BIT(12)
    #define UDC_ECR_OUTPKTHLD           BIT(11)
    #define UDC_ECR_TNPMF(x)            (x << 9)
    #define UDC_ECR_IME                 BIT(8)
    #define UDC_ECR_DUEN                BIT(7)
    #define UDC_ECR_FLUSH               BIT(6)
    #define UDC_ECR_TTE                 BIT(5)
    #define UDC_ECR_TTS_PID0            (0 << 3)
    #define UDC_ECR_TTS_PID1            (1 << 3)
    #define UDC_ECR_TTS_ISO_PID0        (2 << 3)
    #define UDC_ECR_TTS_ISO_PID1        (3 << 3)
    #define UDC_ECR_CDP                 BIT(2)
    #define UDC_ECR_ESS                 BIT(1)
    #define UDC_ECR_IEMS                BIT(0)

/* Byte read count register */
#define UDC_BRCR                        UDC_REG(0x1A)

/* Byte write count register */
#define UDC_BWCR                        UDC_REG(0x1C)

/* Max packet register */
#define UDC_MPR                         UDC_REG(0x1E)

/* DMA control register */
#define UDC_DCR                         UDC_REG(0x20)
    #define UDC_DCR_ARDRD               BIT(5)
    #define UDC_DCR_FMDE                BIT(4)
    #define UDC_DCR_DMDE                BIT(3)
    #define UDC_DCR_TDR                 BIT(2)
    #define UDC_DCR_RDR                 BIT(1)
    #define UDC_DCR_DEN                 BIT(0)

/* DMA transfer counter register */
#define UDC_DTCR                        UDC_REG(0x22)

/* DMA fifo counter register */
#define UDC_DFCR                        UDC_REG(0x24)

/* DMA total transfer counter register (32-bit) */
#define UDC_DTTCR                       UDC_REG(0x26)

/* Endpoint status register 2 (undocumented) */
#define UDC_ESR2                        UDC_REG(0x2A)

/* Endpoint reset register (per-bit) */
#define UDC_ERR                         UDC_REG(0x2C)

/* Buffer registers */
#define UDC_BR(x)                       UDC_REG(0x30 + (x * 2))

/* PHY link interface control register */
#define UDC_PLICR                       UDC_REG(0x50)
    #define UDC_PLICR_PLC(x)            ((x & 0xf) << 8)
    #define UDC_PLICR_LPC(x)            (x & 0xf)

/* PHY control register */
#define UDC_PCR                         UDC_REG(0x52)
    #define UDC_PCR_URSTC               BIT(7)
    #define UDC_PCR_SIDC                BIT(6)
    #define UDC_PCR_OPMD_MASK           (3 << 4)
    #define UDC_PCR_OPMD_NORMAL         (0 << 4)
    #define UDC_PCR_OPMD_DISCONNECT     (1 << 4)
    #define UDC_PCR_OPMD_DISABLE        (2 << 4)
    #define UDC_PCR_TERMSEL             BIT(3)
    #define UDC_PCR_XCRC                BIT(2)
    #define UDC_PCR_SUSPC               BIT(1)
    #define UDC_PCR_PCE                 BIT(0)

/* User test register */
#define UDC_USERTEST                    UDC_REG(0x84C)
    #define UDC_USERTEST_VBUSENB        BIT(15)

/* 32-bit registers */

/* Clock enable register */
#define UDC_CLKENB                      UDC_REG(0x8C0)
    #define UDC_CLKENB_PCLKMODE         BIT(3)
    #define UDC_CLKENB_CLKGENENB        BIT(2)
    #define UDC_CLKENB_DISABLE          (0 << 0)
    #define UDC_CLKENB_DYNAMIC          (2 << 0)
    #define UDC_CLKENB_ALWAYS           (3 << 0)

/* Clock generate register */
#define UDC_CLKGEN                      UDC_REG(0x8C4)
    #define UDC_CLKGEN_CLKDIV(x)        ((x & 0x3f) << 4)
    #define UDC_CLKGEN_CLKSRCSEL_EXT    (3 << 1)
