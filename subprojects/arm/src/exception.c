/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "arm.h"
#include "exception.h"
#include "macros.h"


typedef struct exception_trampolines exception_trampolines_t;
struct exception_trampolines {
    uint32_t reset;
    uint32_t undef;
    uint32_t swi;
    uint32_t pabort;
    uint32_t dabort;
    uint32_t reserved;
    uint32_t irq;
    uint32_t fiq;
};

static exception_trampolines_t *exception_trampolines;
exception_vectors_t *exception_vectors;

extern void default_und_handler(void);
extern void default_swi_handler(void);
extern void default_pabort_handler(void);
extern void default_dabort_handler(void);
extern void default_irq_handler(void);
extern void default_fiq_handler(void);

#define LDR_PC_OFFSET(here, target) ({ \
    uint32_t opcode = 0xE51FF000; \
    int32_t offset = (uintptr_t) (target) - (uintptr_t) (here) - 8; \
    if (offset >= 0) { \
        opcode |= BIT(23); \
    } \
    opcode | (ABS(offset) & 0xFFF); \
})

extern void exception_setup(void);

static void dabort(void)
{
    uint32_t lr;
    __asm __volatile ("mov %0, lr" : "=r" (lr));

    uint32_t dfsr = get_dfsr();
    uint32_t dfar = get_dfar();

    printf("LR: %08lX   DFSR: %08lX   DFAR: %08lX\n", lr, dfsr, dfar);
}

void exception_init(void)
{
    extern uint32_t __vectors_start[]; // NOLINT
    exception_trampolines = (void *) __vectors_start;
    exception_vectors = (void *) exception_trampolines + sizeof(*exception_trampolines);

    exception_trampolines->reset    = LDR_PC_OFFSET(&exception_trampolines->reset, &exception_vectors->reset);
    exception_trampolines->undef    = LDR_PC_OFFSET(&exception_trampolines->undef, &exception_vectors->undef);
    exception_trampolines->swi      = LDR_PC_OFFSET(&exception_trampolines->swi, &exception_vectors->swi);
    exception_trampolines->pabort   = LDR_PC_OFFSET(&exception_trampolines->pabort, &exception_vectors->pabort);
    exception_trampolines->dabort   = LDR_PC_OFFSET(&exception_trampolines->dabort, &exception_vectors->dabort);
    exception_trampolines->reserved = LDR_PC_OFFSET(&exception_trampolines->reserved, &exception_vectors->reserved);
    exception_trampolines->irq      = LDR_PC_OFFSET(&exception_trampolines->irq, &exception_vectors->irq);
    exception_trampolines->fiq      = LDR_PC_OFFSET(&exception_trampolines->fiq, &exception_vectors->fiq);

    exception_vectors->reset        = (exception_vector_fn_t) &exception_trampolines->reset;
    exception_vectors->undef        = (exception_vector_fn_t) default_und_handler;
    exception_vectors->swi          = (exception_vector_fn_t) default_swi_handler;
    exception_vectors->pabort       = (exception_vector_fn_t) default_pabort_handler;
    exception_vectors->dabort       = (exception_vector_fn_t) dabort;//default_dabort_handler;
    exception_vectors->reserved     = (exception_vector_fn_t) &exception_trampolines->reserved;
    exception_vectors->irq          = (exception_vector_fn_t) default_irq_handler;
    exception_vectors->fiq          = (exception_vector_fn_t) default_fiq_handler;

    exception_setup();
}
