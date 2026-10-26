/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "kconfig.h"


/******************************************************************************/
/* Defines */

#define KTICK_MAX                       UINT32_MAX
#define KTICK_TO_MS(ticks)              ((ticks * 1000) / KTIMER_TICK_HZ)
#define MS_TO_KTICK(ms)                 ((ms * KTIMER_TICK_HZ) / 1000)
#define KTASK_STACK_COOKIE              0xBAD4C0DEU


/******************************************************************************/
/* Typedefs */

typedef struct kcond kcond_t;
typedef struct kmut kmut_t;
typedef struct kqueue kqueue_t;
typedef struct ksem ksem_t;
typedef void (*ktask_fn_t)(void *arg);
typedef struct ktask_info ktask_info_t;
typedef struct ktask ktask_t;
typedef uint32_t ktick_t;
typedef int32_t ktimedelta_t;
typedef struct ktimer ktimer_t;
typedef void (*ktimer_cb_t)(ktimer_t *timer);


/******************************************************************************/
/* Data structures */

typedef struct kctx kctx_t;
struct kctx {
    uint32_t nesting;
    uint32_t spsr;
    uint32_t r0;
    uint32_t r1;
    uint32_t r2;
    uint32_t r3;
    uint32_t r4;
    uint32_t r5;
    uint32_t r6;
    uint32_t r7;
    uint32_t r8;
    uint32_t r9;
    uint32_t r10;
    uint32_t r11;
    uint32_t r12;
    uint32_t sp;
    uint32_t lr;
    uint32_t pc;
};

struct kcond {
    ktask_t *waiting;
};

struct kmut {
    ktask_t *owner;
    ktask_t *waiting;
    int original_priority;
    uint32_t count;
};

struct ksem {
    kcond_t cond;
    kmut_t mut;
    volatile uint32_t count;
    uint32_t max;
};

struct kqueue {
    void *buf;
    _Atomic size_t head;
    _Atomic size_t tail;
    size_t capacity;
    size_t item_size;
    kcond_t cond;
};

struct ktask_info {
    const char *name;
    void *stack;
    size_t stack_size;
    ktask_fn_t fn;
    void *arg;
    int priority;
};

struct ktask {
    kctx_t ctx;
    void *stack;
    void *tls;
    size_t stack_size;
    const char *name;
    ktask_t *next;
    int priority;
    bool parked;
    bool zombie;
    bool suspended;
    bool free_stack;
};

struct ktimer {
    ktick_t expiry;
    ktick_t interval;
    ktimer_cb_t cb;
    void *user;
    ktimer_t *next;
};
