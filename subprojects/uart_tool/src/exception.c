/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdint.h>
#include <stdlib.h>

#include "arm.h"
#include "lib/macros.h"


typedef struct vector_trampolines vector_trampolines_t;
struct vector_trampolines {
    uint32_t reset;
    uint32_t undef;
    uint32_t swi;
    uint32_t pabort;
    uint32_t dabort;
    uint32_t reserved;
    uint32_t irq;
    uint32_t fiq;
};

typedef void (*vector_fn_t)(void);

typedef struct vectors vectors_t;
struct vectors {
    vector_fn_t reset;
    vector_fn_t undef;
    vector_fn_t swi;
    vector_fn_t pabort;
    vector_fn_t dabort;
    vector_fn_t reserved;
    vector_fn_t irq;
    vector_fn_t fiq;
};

extern void _und_handler(); // NOLINT
extern void _swi_handler(); // NOLINT
extern void _pabort_handler(); // NOLINT
extern void _dabort_handler(); // NOLINT
extern void _irq_handler(); // NOLINT
extern void _fiq_handler(); // NOLINT

#define LDR_PC_OFFSET(here, target) ({ \
    uint32_t opcode = 0xE51FF000; \
    int32_t offset = (uintptr_t) (target) - (uintptr_t) (here) - 8; \
    if (offset >= 0) { \
        opcode |= BIT(23); \
    } \
    opcode | (ABS(offset) & 0xFFF); \
})

extern void exception_setup(void);

void exception_init(void)
{
    extern uint32_t __vectors_start[]; // NOLINT
    vector_trampolines_t *trampolines = (void *) __vectors_start;
    vectors_t *vectors = (void *) trampolines + sizeof(*trampolines);

    trampolines->reset = LDR_PC_OFFSET(&trampolines->reset, &vectors->reset);
    trampolines->undef = LDR_PC_OFFSET(&trampolines->undef, &vectors->undef);
    trampolines->swi = LDR_PC_OFFSET(&trampolines->swi, &vectors->swi);
    trampolines->pabort = LDR_PC_OFFSET(&trampolines->pabort, &vectors->pabort);
    trampolines->dabort = LDR_PC_OFFSET(&trampolines->dabort, &vectors->dabort);
    trampolines->reserved = LDR_PC_OFFSET(&trampolines->reserved, &vectors->reserved);
    trampolines->irq = LDR_PC_OFFSET(&trampolines->irq, &vectors->irq);
    trampolines->fiq = LDR_PC_OFFSET(&trampolines->fiq, &vectors->fiq);

    vectors->reset = (vector_fn_t) &trampolines->reset;
    vectors->undef = (vector_fn_t) _und_handler;
    vectors->swi = (vector_fn_t) _swi_handler;
    vectors->pabort = (vector_fn_t) _pabort_handler;
    vectors->dabort = (vector_fn_t) _dabort_handler;
    vectors->reserved = (vector_fn_t) &trampolines->reserved;
    vectors->irq = (vector_fn_t) _irq_handler;
    vectors->fiq = (vector_fn_t) _fiq_handler;

    exception_setup();
}
