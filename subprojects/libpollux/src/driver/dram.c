/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stddef.h>
#include <stdint.h>

#include "arm.h"
#include "driver/dram.h"
#include "lib/io.h"
#include "mach/mcuy.h"


#define TMRD(n)     (n << 12)
#define TRP(n)      (n << 4)
#define TRCD(n)     (n << 0)
#define MODESET     (1 << 15)
#define LAT(n)      (n << 12)
#define TRC(n)      (n << 8)
#define TRAS(n)     (n << 4)
#define TWR(n)      (n << 0)
#define RDLAT(n)    (n << 6)
#define CL2         (1)
#define CL25        (2)
#define CL3         (3)

void dram_init(void)
{
    io_clrsetbits16(MCUY_BASE + MCUY_TIME0, 0xF0FF, TMRD(1) | TRP(2) | TRCD(2));
    io_clrsetbits16(MCUY_BASE + MCUY_TIME1, 0x4000, LAT(CL2) | TRC(7) | TRAS(4) | TWR(2));
    io_write16(MCUY_BASE + MCUY_REFRESH, 1025);
    io_clrsetbits16(MCUY_BASE + MCUY_CONTROL, 0x0030, RDLAT(CL2));

	io_write16(MCUY_BASE + MCUY_CLKDELAY, 0x0000);
	io_write16(MCUY_BASE + MCUY_DQSOUTDELAY, 0x0000);
	io_write16(MCUY_BASE + MCUY_DQSINDELAY, 0x0044);

    // ITCM must be enabled to apply changes
    const uint32_t sctlr = get_sctlr();
    set_sctlr(sctlr | SCTLR_I);

    io_setbits16(MCUY_BASE + MCUY_TIME1, MODESET);
    while (io_read16(MCUY_BASE + MCUY_TIME1) & MODESET)
        ;

    set_sctlr(sctlr);
}

size_t dram_detect_size(void)
{
    const uint16_t memcfg = io_read16(MCUY_BASE + MCUY_CFG);

    size_t size = 8 << ((memcfg & 0x3) + 20);
    if ((memcfg & 0xC) == 0x8) {
        size <<= 1;
    }

    // disable cache while we probe
    const uint32_t sctlr = get_sctlr();
    set_sctlr(sctlr & ~SCTLR_C);

    volatile uint32_t *a = (void *) ((size << 1) - 4);
    volatile uint32_t *b = (void *) (size - 4);
    const uint32_t a_saved = *a;
    const uint32_t b_saved = *b;

    *a = 0xAA55AA55;
    *b = 0x55AA55AA;
    if (*a != *b) {
        size >>= 1;
    }

    *a = a_saved;
    *b = b_saved;

    // re-enable cache if disabled
    set_sctlr(sctlr);

    return size;
}
