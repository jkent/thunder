/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "lib/macros.h"


#define SPI0_BASE (0xC0007800)
#define SPI1_BASE (0xC0008000)
#define SPI2_BASE (0xC0008800)

#define SPI_REG(x) (x)

/* Control Register 0 - 16-bit */
#define SPI_CONT0                       SPI_REG(0x00)
    #define SPI_CONT0_ST_RXB            BIT(15)
    #define SPI_CONT0_BRECEIVE          BIT(13)
    #define SPI_CONT0_DMAENB            BIT(12)
    #define SPI_CONT0_ENB               BIT(11)
    #define SPI_CONT0_FFCLR             BIT(10)
    #define SPI_CONT0_EXTCLKSEL         BIT(9)
    #define SPI_CONT0_NUMBIT_MASK       GENMASK(8, 5)
    #define SPI_CONT0_NUMBIT(x)         (((x) - 1) << 5)
    #define SPI_CONT0_DIVCNT_MASK       GENMASK(4, 0)
    #define SPI_CONT0_DIVCNT(x)         (((x) - 1) << 0)

/* Control Register 1 - 16-bit */
#define SPI_CONT1                       SPI_REG(0x02)
    #define SPI_CONT1_BYTE_SWAP         BIT(5)
    #define SPI_CONT1_SLAVE_SEL         BIT(4)
    #define SPI_CONT1_SCLKPOL           BIT(3)
    #define SPI_CONT1_SCLKSH            BIT(2)
    #define SPI_CONT1_SPI_MODE          BIT(0)

/* Data Register - 16-bit */
#define SPI_DATA                        SPI_REG(0x04)

/* Status Register - 16-bit */
#define SPI_STATUS                      SPI_REG(0x06)
    #define SPI_STATUS_IRQEENB          BIT(15)
    #define SPI_STATUS_IRQWENB          BIT(14)
    #define SPI_STATUS_IRQRENB          BIT(13)
    #define SPI_STATUS_TXSREMPTY        BIT(8)
    #define SPI_STATUS_IRQE             BIT(6)
    #define SPI_STATUS_IRQW             BIT(5)
    #define SPI_STATUS_IRQR             BIT(4)
    #define SPI_STATUS_WFFFULL          BIT(3)
    #define SPI_STATUS_WFFEMPTY         BIT(2)
    #define SPI_STATUS_RFFFULL          BIT(1)
    #define SPI_STATUS_RFFEMPTY         BIT(0)

/* Burst Receive Size Register - 16-bit */
#define SPI_RXBRSZ                      SPI_REG(0x08)

/* Clock Enable Register - 32-bit */
#define SPI_CLKENB                      SPI_REG(0x40)
    #define SPI_CLKENB_PCLKMODE         BIT(3)
    #define SPI_CLKENB_CLKGENENB        BIT(2)

/* Clock Generator Register - 32-bit */
#define SPI_CLKGEN                      SPI_REG(0x44)
    #define SPI_CLKGEN_CLKDIV_MASK      GENMASK(9, 4)
    #define SPI_CLKGEN_CLKDIV(x)        (((x) - 1) << 4)
    #define SPI_CLKGEN_CLKSRCSEL_MASK   GENMASK(3, 1)
    #define SPI_CLKGEN_CLKSRCSEL_PLL0   (0 << 1)
    #define SPI_CLKGEN_CLKSRCSEL_PLL1   (1 << 1)
