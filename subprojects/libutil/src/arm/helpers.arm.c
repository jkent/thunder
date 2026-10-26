/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdint.h>

#if defined(__thumb__)
#include "arm.h"
#endif


uint32_t clz(uint32_t value)
{
    uint32_t zeros;
    __asm__ __volatile__("clz %0, %1" : "=r"(zeros) : "r"(value));
    return zeros;
}

uint32_t get_cpsr(void)
{
    uint32_t cpsr;

    __asm__ __volatile__ ("mrs %0, cpsr" : "=r"(cpsr) :: "memory");
    return cpsr;
}

void set_cpsr_c(uint32_t cpsr_c)
{
    __asm__ __volatile__ ("msr cpsr_c, %0" :: "r"(cpsr_c) : "memory");
}

void cpsr_clear(uint32_t bits)
{
    uint32_t temp;

    __asm__ __volatile__ ("\t"
        "mrs %0, cpsr\n\t"
        "bic %0, %0, %1\n\t"
        "msr cpsr_c, %0"
        : "=&r"(temp) : "r"(bits));
}

void cpsr_set(uint32_t bits)
{
    uint32_t temp;

    __asm__ __volatile__ ("\t"
        "mrs %0, cpsr\n\t"
        "orr %0, %0, %1\n\t"
        "msr cpsr_c, %0"
        : "=&r"(temp) : "r"(bits));
}

uint32_t get_sctlr(void)
{
    uint32_t sctlr;
    __asm__ __volatile__ ("mrc p15, 0, %0, c1, c0, 0" : "=r"(sctlr));
    return sctlr;
}

void set_sctlr(uint32_t sctlr)
{
    __asm__ __volatile__ ("mcr p15, 0, %0, c1, c0, 0" :: "r"(sctlr));
}

uint32_t get_ttbr(void)
{
    uint32_t ttbr;
    __asm__ __volatile__ ("mrc p15, 0, %0, c2, c0, 0" : "=r"(ttbr));
    return ttbr;
}

void set_ttbr(uint32_t ttbr)
{
    __asm__ __volatile__ ("mcr p15, 0, %0, c2, c0, 0" :: "r"(ttbr));
}

uint32_t get_dacr(void)
{
    uint32_t dacr;
    __asm__ __volatile__ ("mrc p15, 0, %0, c3, c0, 0" : "=r"(dacr));
    return dacr;
}

void set_dacr(uint32_t dacr)
{
    __asm__ __volatile__ ("mcr p15, 0, %0, c3, c0, 0" :: "r"(dacr));
}

uint32_t get_dfsr(void)
{
    uint32_t dfsr;
    __asm__ __volatile__ ("mrc p15, 0, %0, c5, c0, 0" : "=r"(dfsr));
    return dfsr;
}

void set_dfsr(uint32_t dfsr)
{
    __asm__ __volatile__ ("mcr p15, 0, %0, c5, c0, 0" :: "r"(dfsr));
}

uint32_t get_ifsr(void)
{
    uint32_t ifsr;
    __asm__ __volatile__ ("mrc p15, 0, %0, c5, c0, 1" : "=r"(ifsr));
    return ifsr;
}

void set_ifsr(uint32_t ifsr)
{
    __asm__ __volatile__ ("mcr p15, 0, %0, c5, c0, 1" :: "r"(ifsr));
}

uint32_t get_dfar(void)
{
    uint32_t dfar;
    __asm__ __volatile__ ("mrc p15, 0, %0, c6, c0, 0" : "=r"(dfar));
    return dfar;
}

void set_dfar(uint32_t dfar)
{
    __asm__ __volatile__ ("mcr p15, 0, %0, c6, c0, 0" :: "r"(dfar));
}

void wfi(void)
{
    __asm__ __volatile__ ("mcr p15, 0, r0, c7, c0, 4");
}

void isb(void)
{
    __asm__ __volatile__ ("mcr p15, 0, r0, c7, c5, 4");
    __asm__ __volatile__ ("mov pc, pc");
}

void dwb(void)
{
    __asm__ __volatile__("mcr p15, 0, r0, c7, c10, 4");
}
