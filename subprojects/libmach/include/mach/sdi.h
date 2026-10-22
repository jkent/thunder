/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "lib/macros.h"


#define SDI0_BASE 0xC0009800
#define SDI1_BASE 0xC000C800

#define SDI_REG(x) (x)

/* Control Register */
#define SDI_CTRL                        SDI_REG(0x00)
    #define SDI_CTRL_ABORT_RDATA        BIT(8)
    #define SDI_CTRL_SEND_IRQ_RESP      BIT(7)
    #define SDI_CTRL_READ_WAIT          BIT(6)
    #define SDI_CTRL_DMA_ENA            BIT(5)
    #define SDI_CTRL_INT_ENA            BIT(4)
    #define SDI_CTRL_DMARST             BIT(2)
    #define SDI_CTRL_FIFORST            BIT(1)
    #define SDI_CTRL_CTRLRST            BIT(0)

/* Clock Divider Register */
#define SDI_CLKDIV                      SDI_REG(0x08)

/* Clock Enable Register */
#define SDI_CLKENA                      SDI_REG(0x10)
    #define SDI_CLKENA_LOWPWR           BIT(16)
    #define SDI_CLKENA_CLKENA           BIT(0)

/* Timeout Register */
#define SDI_TMOUT                       SDI_REG(0x14)
    #define SDI_TMOUT_DTMOUT(x)         ((x) << 8)
    #define SDI_TMOUT_RSPTMOUT(x)       ((x) << 0)

/* Card Type Register */
#define SDI_CTYPE                       SDI_REG(0x18)
    #define SDI_CTYPE_8BIT              BIT(16)
    #define SDI_CTYPE_1BIT              (0 << 0)
    #define SDI_CTYPE_4BIT              BIT(0)

/* Block Size Register */
#define SDI_BLKSIZ                      SDI_REG(0x1C)

/* Byte Count Register */
#define SDI_BYTCNT                      SDI_REG(0x20)

/* Interrupt Mask Register */
#define SDI_INTMSK                      SDI_REG(0x24)
    #define SDI_INT_SDIO                BIT(16)
    #define SDI_INT_EBE                 BIT(15)
    #define SDI_INT_ACD                 BIT(14)
    #define SDI_INT_SBE                 BIT(13)
    #define SDI_INT_HLE                 BIT(12)
    #define SDI_INT_FRUN                BIT(11)
    #define SDI_INT_HTO                 BIT(10)
    #define SDI_INT_DRTO                BIT(9)
    #define SDI_INT_RTO                 BIT(8)
    #define SDI_INT_DCRC                BIT(7)
    #define SDI_INT_RCRC                BIT(6)
    #define SDI_INT_RXDR                BIT(5)
    #define SDI_INT_TXDR                BIT(4)
    #define SDI_INT_DTO                 BIT(3)
    #define SDI_INT_CD                  BIT(2)
    #define SDI_INT_RE                  BIT(1)
    #define SDI_INT_ERROR               (SDI_INT_EBE | \
                                         SDI_INT_SBE | \
                                         SDI_INT_HLE | \
                                         SDI_INT_FRUN | \
                                         SDI_INT_DRTO | \
                                         SDI_INT_RTO | \
                                         SDI_INT_DCRC | \
                                         SDI_INT_RCRC | \
                                         SDI_INT_RE)

/* Command Argument Register */
#define SDI_CMDARG                      SDI_REG(0x28)

/* Command Register */
#define SDI_CMD                         SDI_REG(0x2C)
    #define SDI_CMD_STARTCMD            BIT(31)
    #define SDI_CMD_UPDATECLKONLY       BIT(21)
    #define SDI_CMD_CARDNUM(x)          ((x) << 16)
    #define SDI_CMD_SENDINIT            BIT(15)
    #define SDI_CMD_STOPABORT           BIT(14)
    #define SDI_CMD_WAITPRVDAT          BIT(13)
    #define SDI_CMD_SENDAUTOSTOP        BIT(12)
    #define SDI_CMD_TRMODE              BIT(11)
    #define SDI_CMD_RW                  BIT(10)
    #define SDI_CMD_DATEXP              BIT(9)
    #define SDI_CMD_CHKRSPCRC           BIT(8)
    #define SDI_CMD_RSPLEN              BIT(7)
    #define SDI_CMD_RSPEXP              BIT(6)
    #define SDI_CMD_CMDINDEX(x)         ((x) << 0)

/* Response Register 0 */
#define SDI_RESP0                       SDI_REG(0x30)

/* Response Register 1 */
#define SDI_RESP1                       SDI_REG(0x34)

/* Response Register 2 */
#define SDI_RESP2                       SDI_REG(0x38)

/* Response Register 3 */
#define SDI_RESP3                       SDI_REG(0x3C)

/* Masked Interrupt Status Register */
#define SDI_MINTSTS                     SDI_REG(0x40)

/* Raw Interrupt Status Register */
#define SDI_RINTSTS                     SDI_REG(0x44)

/* Status Register */
#define SDI_STATUS                      SDI_REG(0x48)
    #define SDI_STATUS_DMAREQ           BIT(31)
    #define SDI_STATUS_DMAACK           BIT(30)
    #define SDI_STATUS_FIFOCOUNT(x)     (((x) >> 17) & 0x1f)
    #define SDI_STATUS_RSPINDEX(x)      (((x) >> 11) & 0x3f)
    #define SDI_STATUS_FSMBUSY          BIT(10)
    #define SDI_STATUS_DATABUSY         BIT(9)
    #define SDI_STATUS_CPRESENT         BIT(8)
    #define SDI_STATUS_CMDFSM(x)        (((x) >> 4) & 0xf)
    #define SDI_STATUS_FIFOFULL         BIT(3)
    #define SDI_STATUS_FIFOEMPTY        BIT(2)
    #define SDI_STATUS_TXWMARK          BIT(1)
    #define SDI_STATUS_RXWMARK          BIT(0)

/* FIFO Threshold Watermark Register */
#define SDI_FIFOTH                      SDI_REG(0x4C)
    #define SDI_FIFOTH_RXTH(x)          ((x) << 16)
    #define SDI_FIFOTH_TXTH(x)          ((x) << 0)

/* Transferred Card Byte Count Register */
#define SDI_TCBCNT                      SDI_REG(0x5C)

/* Transferred Host Byte Count Register */
#define SDI_TBBCBT                      SDI_REG(0x60)

/* Data Register */
#define SDI_DAT                         SDI_REG(0x100)

/* System Clock Enable Register */
#define SDI_SYSCLKENB                   SDI_REG(0x7c0)
    #define SDI_SYSCLKENB_PCLKMODE      BIT(3)
    #define SDI_SYSCLKENB_CLKGENENB     BIT(2)

/* Clock Generator Register */
#define SDI_CLKGEN                      SDI_REG(0x7c4)
    #define SDI_CLKGEN_CLKDIV0(x)       ((x) << 4)
    #define SDI_CLKGEN_CLKSRCSEL_MASK   (7 << 1)
    #define SDI_CLKGEN_CLKSRCSEL_PCLK   (0 << 1)
    #define SDI_CLKGEN_CLKSRCSEL_PLL0   (1 << 1)
    #define SDI_CLKGEN_CLKSRCSEL_PLL1   (2 << 1)
