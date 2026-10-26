/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <stdint.h>

#include "kcrit.h"
#include "kcond.h"
#include "kmut.h"
#include "kmut_priv.h"
#include "ktask.h"
#include "ktask_priv.h"
#include "ktimer.h"
#include "ktypes.h"


/******************************************************************************/
/* Internal typedefs */

typedef struct _kcond_user _kcond_user_t; // NOLINT


/******************************************************************************/
/* Internal data structures */

struct _kcond_user {
    kcond_t *cond;
    ktask_t *task;
    bool timeout;
};


/******************************************************************************/
/* Internal functions */

static void _kcond_timeout_cb(ktimer_t *timer) // NOLINT
{
    _kcond_user_t *user = (_kcond_user_t *) timer->user;

    KCRIT_BEGIN();
    user->timeout = true;
    if (_ktask_list_remove(&user->cond->waiting, user->task)) {
        _ktask_list_add_priority(&_ktask_list, user->task);
    }
    ktask_switch();
    KCRIT_END();
}


/******************************************************************************/
/* Public functions */

void kcond_signal(kcond_t *cond)
{
    KCRIT_BEGIN();
    ktask_t *task = _ktask_list_pop(&cond->waiting);
    if (task) {
        _ktask_list_add_priority(&_ktask_list, task);
        if (task->priority >= _ktask_active->priority) {
            ktask_switch();
        }
    }
    KCRIT_END();
}

void kcond_broadcast(kcond_t *cond)
{
    KCRIT_BEGIN();
    if (_ktask_list_splice_priority(&_ktask_list, &cond->waiting)) {
        ktask_switch();
    }
    KCRIT_END();
}

bool kcond_wait(kcond_t *cond, kmut_t *mut, ktick_t ticks)
{
    KCRIT_BEGIN();
    _kcond_user_t user = {
        .cond = cond,
        .task = _ktask_active,
        .timeout = false,
    };
    ktimer_t timer;

    if (mut) {
        _kmut_unlock(mut);
    }
    _ktask_list_add_priority(&cond->waiting, user.task);
    if (ticks != KTICK_MAX) {
        ktimer_start(&timer, ticks, false, _kcond_timeout_cb, &user);
    }
    KCRIT_BREAK();
    if (ticks != KTICK_MAX && !user.timeout) {
        ktimer_stop(&timer);
    }
    if (mut) {
        _kmut_lock(mut);
    }
    return !user.timeout;
    KCRIT_END();
}
