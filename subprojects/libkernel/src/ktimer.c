/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "driver/irq.h"
#include "driver/systimer.h"

#include "kcrit.h"
#include "ktimer.h"
#include "ktypes.h"


/******************************************************************************/
/* Internal variables */

ktimer_t *_ktimers; // NOLINT
volatile ktick_t _ktimer_now; // NOLINT


/******************************************************************************/
/* Internal functions */

static inline void _ktimer_list_add(ktimer_t **list, ktimer_t *timer) // NOLINT
{
    timer->next = *list;
    *list = timer;
}

static inline void _ktimer_list_add_sorted(ktimer_t **list, ktimer_t *timer) // NOLINT
{
    while (*list && (ktimedelta_t)((*list)->expiry - timer->expiry) <= 0) {
        list = &((*list)->next);
    }
    _ktimer_list_add(list, timer);
}

static inline ktimer_t *_ktimer_list_pop(ktimer_t **list) // NOLINT
{
    ktimer_t *timer = *list;
    *list = timer->next;
    timer->next = NULL;
    return timer;
}

static inline void _ktimer_list_remove(ktimer_t **list, ktimer_t *timer) // NOLINT
{
    while (*list && *list != timer) {
        list = &((*list)->next);
    }
    if (*list) {
        *list = timer->next;
        timer->next = NULL;
    }
}

// ReSharper disable once CppUseInternalLinkage
void _ktimer_init(void) // NOLINT
{
    systimer_init(KTIMER_TICK_HZ);
    irq_set_fiq(IRQN_SYSTIMER, true);
    irq_enable(IRQN_SYSTIMER);
}

// ReSharper disable once CppUseInternalLinkage
void _ktimer_handler(void *arg) // NOLINT
{
    (void) arg;

    systimer_clear();
    _ktimer_now += 1;

    _irq_context = true;
    while (_ktimers && (ktimedelta_t)(_ktimers->expiry - _ktimer_now) <= 0) {
        ktimer_t *timer = _ktimer_list_pop(&_ktimers);
        if (timer->cb != NULL) {
            timer->cb(timer);
        }
        if (timer->interval != 0) {
            timer->expiry += timer->interval;
            _ktimer_list_add_sorted(&_ktimers, timer);
        }
    }
    _irq_context = false;
}


/******************************************************************************/
/* Public functions */

ktick_t ktimer_now(void)
{
    return _ktimer_now;
}

void ktimer_start(ktimer_t *timer, ktick_t ticks, bool periodic,
                  const ktimer_cb_t cb, void *user)
{
    timer->expiry = _ktimer_now + ticks;
    timer->interval = periodic ? ticks : 0;
    timer->cb = cb;
    timer->user = user;
    IRQN_CRITICAL_BEGIN(IRQN_SYSTIMER);
    _ktimer_list_add_sorted(&_ktimers, timer);
    IRQN_CRITICAL_END(IRQN_SYSTIMER);
}

void ktimer_stop(ktimer_t *timer)
{
    IRQN_CRITICAL_BEGIN(IRQN_SYSTIMER);
    _ktimer_list_remove(&_ktimers, timer);
    IRQN_CRITICAL_END(IRQN_SYSTIMER);
}
