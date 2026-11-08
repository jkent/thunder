/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

typedef void (*exception_vector_fn_t)(void);

typedef struct exception_vectors exception_vectors_t;
struct exception_vectors {
    exception_vector_fn_t reset;
    exception_vector_fn_t undef;
    exception_vector_fn_t swi;
    exception_vector_fn_t pabort;
    exception_vector_fn_t dabort;
    exception_vector_fn_t reserved;
    exception_vector_fn_t irq;
    exception_vector_fn_t fiq;
};

extern exception_vectors_t *exception_vectors;

extern void exception_init(void);
