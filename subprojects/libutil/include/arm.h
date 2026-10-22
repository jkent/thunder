/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "lib/macros.h"


#define MODE_USR 0x10
#define MODE_FIQ 0x11
#define MODE_IRQ 0x12
#define MODE_SVC 0x13
#define MODE_ABT 0x17
#define MODE_UND 0x1B
#define MODE_SYS 0x1F

#define CPSR_I BIT(7)
#define CPSR_F BIT(6)
#define CPSR_T BIT(5)

#define SCTLR_V BIT(13)
#define SCTLR_I BIT(12)
#define SCTLR_C BIT(2)
#define SCTLR_M BIT(0)


#ifndef __ASSEMBLER__

#include <stdint.h>

    
#if defined(__thumb__)

uint32_t clz(uint32_t value);

uint32_t get_cpsr(void);
void set_cpsr_c(uint32_t cpsr_c);
void cpsr_clear(uint32_t bits);
void cpsr_set(uint32_t bits);

uint32_t get_sctlr(void);
void set_sctlr(uint32_t sctlr);
uint32_t get_ttbr(void);
void set_ttbr(uint32_t ttbr);
uint32_t get_dacr(void);
void set_dacr(uint32_t dacr);
uint32_t get_dfsr(void);
void set_dfsr(uint32_t dfsr);
uint32_t get_ifsr(void);
void set_ifsr(uint32_t ifsr);
uint32_t get_dfar(void);
void set_dfar(uint32_t dfar);
void wfi(void);
void isb(void);
void dsb(void); 

#else

static inline uint32_t clz(uint32_t value)
{
    uint32_t zeros;
    __asm__ __volatile__ ("clz %0, %1" : "=r"(zeros) : "r"(value));
    return zeros;
}

static inline uint32_t get_cpsr(void)
{
    uint32_t cpsr;

    __asm__ __volatile__ ("mrs %0, cpsr" : "=r"(cpsr) :: "memory");
    return cpsr;
}

static inline void set_cpsr_c(uint32_t cpsr_c)
{
    __asm__ __volatile__ ("msr cpsr_c, %0" :: "r"(cpsr_c) : "memory");
}

static inline void cpsr_clear(uint32_t bits)
{
    uint32_t temp;

    __asm__ __volatile__ ("\t"
        "mrs %0, cpsr\n\t"
        "bic %0, %0, %1\n\t"
        "msr cpsr_c, %0"
        : "=&r"(temp) : "r"(bits));
}

static inline void cpsr_set(uint32_t bits)
{
    uint32_t temp;

    __asm__ __volatile__ ("\t"
        "mrs %0, cpsr\n\t"
        "orr %0, %0, %1\n\t"
        "msr cpsr_c, %0"
        : "=&r"(temp) : "r"(bits));
}

static inline uint32_t get_sctlr(void)
{
    uint32_t sctlr;
    __asm__ __volatile__ ("mrc p15, 0, %0, c1, c0, 0" : "=r"(sctlr));
    return sctlr;
}

static inline void set_sctlr(uint32_t sctlr)
{
    __asm__ __volatile__ ("mcr p15, 0, %0, c1, c0, 0" :: "r"(sctlr));
}

static inline uint32_t get_ttbr(void)
{
    uint32_t ttbr;
    __asm__ __volatile__ ("mrc p15, 0, %0, c2, c0, 0" : "=r"(ttbr));
    return ttbr;
}

static inline void set_ttbr(uint32_t ttbr)
{
    __asm__ __volatile__ ("mcr p15, 0, %0, c2, c0, 0" :: "r"(ttbr));
}

static inline uint32_t get_dacr(void)
{
    uint32_t dacr;
    __asm__ __volatile__ ("mrc p15, 0, %0, c3, c0, 0" : "=r"(dacr));
    return dacr;
}

static inline void set_dacr(uint32_t dacr)
{
    __asm__ __volatile__ ("mcr p15, 0, %0, c3, c0, 0" :: "r"(dacr));
}

static inline uint32_t get_dfsr(void)
{
    uint32_t dfsr;
    __asm__ __volatile__ ("mrc p15, 0, %0, c5, c0, 0" : "=r"(dfsr));
    return dfsr;
}

static inline void set_dfsr(uint32_t dfsr)
{
    __asm__ __volatile__ ("mcr p15, 0, %0, c5, c0, 0" :: "r"(dfsr));
}

static inline uint32_t get_ifsr(void)
{
    uint32_t ifsr;
    __asm__ __volatile__ ("mrc p15, 0, %0, c5, c0, 1" : "=r"(ifsr));
    return ifsr;
}

static inline void set_ifsr(uint32_t ifsr)
{
    __asm__ __volatile__ ("mcr p15, 0, %0, c5, c0, 1" :: "r"(ifsr));
}

static inline uint32_t get_dfar(void)
{
    uint32_t dfar;
    __asm__ __volatile__ ("mrc p15, 0, %0, c6, c0, 0" : "=r"(dfar));
    return dfar;
}

static inline void set_dfar(uint32_t dfar)
{
    __asm__ __volatile__ ("mcr p15, 0, %0, c6, c0, 0" :: "r"(dfar));
}

static inline void wfi(void)
{
    __asm__ __volatile__ ("mcr p15, 0, r0, c7, c0, 4");
}

static inline void isb(void)
{
    __asm__ __volatile__ ("mcr p15, 0, r0, c7, c5, 4");
    __asm__ __volatile__ ("mov pc, pc");
}

static inline void dsb(void)
{
    __asm__ __volatile__("mcr p15, 0, r0, c7, c10, 4");
}

#endif

#define enable_irqs() cpsr_clear(CPSR_I | CPSR_F)
#define disable_irqs() cpsr_set(CPSR_I | CPSR_F)

#endif
