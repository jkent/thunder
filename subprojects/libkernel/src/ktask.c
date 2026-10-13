/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <malloc.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "arm.h"
#include "driver/irq.h"
#include "driver/uart.h"
#include "lib/tls.h"

#include "kcrit.h"
#include "kctx_priv.h"
#include "ktask.h"
#include "ktask_priv.h"
#include "ktimer.h"
#include "ktimer_priv.h"
#include "ktypes.h"


/******************************************************************************/
/* Internal variables */

ktask_t *_ktask_active; // NOLINT
ktask_t *_ktask_list; // NOLINT
bool _ktask_yield_request; // NOLINT


/******************************************************************************/
/* Internal functions */

/* Helper function for unregistering a task upon a task's return. */
static void _ktask_return(void) // NOLINT
{
    ktask_unregister(NULL);
}

/* The idle task.  It will put the processor asleep until the next interrupt
 * and after it wakes up it yields to the next task. */
// ReSharper disable once CppParameterMayBeConstPtrOrRef
static void _ktask_idle_fn(void *arg) // NOLINT
{
    (void) arg;

    while (true) {
        KTASK_IDLE_HOOK();
        ktask_yield();
    }
}

static inline ktask_t *_ktask_register_idle(void) // NOLINT
{
    static ktask_t task;
    static uint32_t stack[KTASK_IDLE_STACK / sizeof(uint32_t)] __aligned(8);

    ktask_info_t task_info = {
        .name = "idle task",
        .stack = stack,
        .stack_size = sizeof(stack),
        .fn = _ktask_idle_fn,
        .priority = -10,
    };

    ktask_register(&task, &task_info);

    return &task;
}

// ReSharper disable once CppUseInternalLinkage
void _ktask_switch_impl(void) // NOLINT
{
    ktask_t *task = _ktask_active;

    if (!task->zombie) {
        if ((void *)task->ctx.sp > task->stack + task->stack_size) {
            uart0_puts("Stack underflow in '"); uart0_puts(task->name); uart0_puts("'.\r\n");
            ktask_unregister(task);
        } else if ((void *)task->ctx.sp <= task->stack) {
            uart0_puts("Stack overflow in '"); uart0_puts(task->name); uart0_puts("'.\r\n");
            ktask_unregister(task);
        } else if (*(uint32_t *)task->stack != KTASK_STACK_COOKIE) {
            uart0_puts("Stack cookie corrupted in '"); uart0_puts(task->name); uart0_puts("'.\r\n");
            ktask_unregister(task);
        } else if (!task->parked) {
            _ktask_list_add_priority(&_ktask_list, task);
        }
     }

    /* Pop off tasks until we find the first non-suspended, non-zombie task. */
    do {
        if (task->zombie && task->free_stack) {
            free(task->stack);
        }
        task = _ktask_list_pop(&_ktask_list);
    } while (task->suspended || task->zombie);

    _ktask_active = task;
    _set_tls(task->tls);
    _ktask_yield_request = false;
}

// ReSharper disable once CppParameterMayBeConstPtrOrRef
static void _ktask_sleep_cb(ktimer_t *timer) // NOLINT
{
    KCRIT_BEGIN();
    ktask_t *task = (ktask_t *) timer->user;
    _ktask_list_add_priority(&_ktask_list, task);
    ktask_switch();
    KCRIT_END();
}


/******************************************************************************/
/* Public functions */

void ktask_register(ktask_t *task, const ktask_info_t *info)
{
    uint32_t isa = !!((uintptr_t) info->fn & 1) ? 0x20 : 0;
    void *stack = info->stack;

    if (stack == NULL) {
        stack = memalign(8, info->stack_size);
    }

    size_t tls_size = DIV_ROUND_UP(_tls_size(), 8) * 8;
    void *tls = stack + info->stack_size - tls_size;

    memset(task, 0, sizeof(*task));
    task->stack = stack;
    task->tls = tls;
    task->stack_size = info->stack_size - tls_size;
    task->name = info->name;
    task->priority = info->priority;
    task->free_stack = info->stack == NULL;

    _init_tls(tls);

    memset(&task->ctx, 0, sizeof(task->ctx));
    task->ctx.spsr = (uint32_t) MODE_SYS | isa;
    task->ctx.sp = (uint32_t) tls;
    task->ctx.r0 = (uint32_t) info->arg;
    task->ctx.lr = (uint32_t) _ktask_return;
    task->ctx.pc = (uint32_t) info->fn + 4;

    *(uint32_t *) task->stack = KTASK_STACK_COOKIE;

    KCRIT_BEGIN();
    _ktask_list_add_priority(&_ktask_list, task);
    if (_ktask_active != NULL && task->priority > _ktask_active->priority) {
        ktask_switch();
    }
    KCRIT_END();
}

void ktask_unregister(ktask_t *task)
{
    KCRIT_BEGIN();
    if (task == NULL) {
        task = _ktask_active;
    }
    _ktask_list_remove(&_ktask_list, task);
    task->zombie = true;
    if (task == _ktask_active) {
        ktask_switch();
    }
    KCRIT_END();
}

void ktask_start(void)
{
    _ktimer_init();
    _ktask_register_idle();
    _ktask_active = _ktask_list_pop(&_ktask_list);
    _set_tls(_ktask_active->tls);
    _ktask_ctx_restore();
}

ktask_t *ktask_current(void)
{
    return _ktask_active;
}

void ktask_yield(void)
{
    KCRIT_BEGIN();
    ktask_t *task = _ktask_list_head(&_ktask_list);
    if (task == NULL || task->priority >= _ktask_active->priority) {
        ktask_switch();
    }
    KCRIT_END();
}

void ktask_suspend(ktask_t *task)
{
    KCRIT_BEGIN();
    if (task == NULL) {
        task = _ktask_active;
    }
    task->suspended = true;
    if (task == _ktask_active) {
        ktask_switch();
    }
    KCRIT_END();
}

void ktask_resume(ktask_t *task)
{
    KCRIT_BEGIN();
    task->suspended = false;
    if (task->parked) {
        return;
    }
    _ktask_list_add_priority(&_ktask_list, task);
    if (task->priority > _ktask_active->priority) {
        ktask_switch();
    }
    KCRIT_END();
}

void ktask_sleep(const ktick_t ticks)
{
    ktimer_t timer;

    KCRIT_BEGIN();
    ktask_t *task = _ktask_active;
    task->parked = true;
    ktimer_start(&timer, ticks, false, _ktask_sleep_cb, task);
    ktask_switch();
    KCRIT_END();
}

void ktask_switch(void)
{
    _ktask_yield_request = true;
    if (!_irq_context) {
        __asm__ __volatile__ ("swi #0" ::: "memory");
    }
}

void swi_handler(const kctx_t *ctx, const int swi)
{
    if (swi == 0) {
        _ktask_switch_impl();
    }
}
