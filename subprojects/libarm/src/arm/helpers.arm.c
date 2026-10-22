/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdint.h>

#if defined(__thumb__)
#include "arm.h"
#endif


// ReSharper disable once CppUseInternalLinkage
uint32_t clz(uint32_t value)
{
    uint32_t zeros;
    __asm__ __volatile__("clz %0, %1" : "=r"(zeros) : "r"(value));
    return zeros;
}

// ReSharper disable once CppUseInternalLinkage
uint32_t get_cpsr(void)
{
    uint32_t cpsr;

    __asm__ __volatile__ ("mrs %0, cpsr" : "=r"(cpsr) :: "memory");
    return cpsr;
}

// ReSharper disable once CppUseInternalLinkage
void set_cpsr_c(uint32_t cpsr_c)
{
    __asm__ __volatile__ ("msr cpsr_c, %0" :: "r"(cpsr_c) : "memory");
}

// ReSharper disable once CppUseInternalLinkage
void cpsr_clear(uint32_t bits)
{
    uint32_t temp;

    __asm__ __volatile__ ("\t"
        "mrs %0, cpsr\n\t"
        "bic %0, %0, %1\n\t"
        "msr cpsr_c, %0"
        : "=&r"(temp) : "r"(bits));
}

// ReSharper disable once CppUseInternalLinkage
void cpsr_set(uint32_t bits)
{
    uint32_t temp;

    __asm__ __volatile__ ("\t"
        "mrs %0, cpsr\n\t"
        "orr %0, %0, %1\n\t"
        "msr cpsr_c, %0"
        : "=&r"(temp) : "r"(bits));
}

// ReSharper disable once CppUseInternalLinkage
uint32_t get_sctlr(void)
{
    uint32_t sctlr;
    __asm__ __volatile__ ("mrc p15, 0, %0, c1, c0, 0" : "=r"(sctlr));
    return sctlr;
}

// ReSharper disable once CppUseInternalLinkage
void set_sctlr(uint32_t sctlr)
{
    __asm__ __volatile__ ("mcr p15, 0, %0, c1, c0, 0" :: "r"(sctlr));
}

// ReSharper disable once CppUseInternalLinkage
uint32_t get_ttbr(void)
{
    uint32_t ttbr;
    __asm__ __volatile__ ("mrc p15, 0, %0, c2, c0, 0" : "=r"(ttbr));
    return ttbr;
}

// ReSharper disable once CppUseInternalLinkage
void set_ttbr(uint32_t ttbr)
{
    __asm__ __volatile__ ("mcr p15, 0, %0, c2, c0, 0" :: "r"(ttbr));
}

// ReSharper disable once CppUseInternalLinkage
uint32_t get_dacr(void)
{
    uint32_t dacr;
    __asm__ __volatile__ ("mrc p15, 0, %0, c3, c0, 0" : "=r"(dacr));
    return dacr;
}

// ReSharper disable once CppUseInternalLinkage
void set_dacr(uint32_t dacr)
{
    __asm__ __volatile__ ("mcr p15, 0, %0, c3, c0, 0" :: "r"(dacr));
}

// ReSharper disable once CppUseInternalLinkage
uint32_t get_dfsr(void)
{
    uint32_t dfsr;
    __asm__ __volatile__ ("mrc p15, 0, %0, c5, c0, 0" : "=r"(dfsr));
    return dfsr;
}

// ReSharper disable once CppUseInternalLinkage
void set_dfsr(uint32_t dfsr)
{
    __asm__ __volatile__ ("mcr p15, 0, %0, c5, c0, 0" :: "r"(dfsr));
}

// ReSharper disable once CppUseInternalLinkage
uint32_t get_ifsr(void)
{
    uint32_t ifsr;
    __asm__ __volatile__ ("mrc p15, 0, %0, c5, c0, 1" : "=r"(ifsr));
    return ifsr;
}

// ReSharper disable once CppUseInternalLinkage
void set_ifsr(uint32_t ifsr)
{
    __asm__ __volatile__ ("mcr p15, 0, %0, c5, c0, 1" :: "r"(ifsr));
}

// ReSharper disable once CppUseInternalLinkage
uint32_t get_dfar(void)
{
    uint32_t dfar;
    __asm__ __volatile__ ("mrc p15, 0, %0, c6, c0, 0" : "=r"(dfar));
    return dfar;
}

// ReSharper disable once CppUseInternalLinkage
void set_dfar(uint32_t dfar)
{
    __asm__ __volatile__ ("mcr p15, 0, %0, c6, c0, 0" :: "r"(dfar));
}

// ReSharper disable once CppUseInternalLinkage
void wfi(void)
{
    __asm__ __volatile__ ("mcr p15, 0, r0, c7, c0, 4");
}

// ReSharper disable once CppUseInternalLinkage
void isb(void)
{
    __asm__ __volatile__ ("mcr p15, 0, r0, c7, c5, 4");
    __asm__ __volatile__ ("mov pc, pc");
}

// ReSharper disable once CppUseInternalLinkage
void dsb(void)
{
    __asm__ __volatile__("mcr p15, 0, r0, c7, c10, 4");
}
