/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "kcrit.h"
#include "kmut.h"
#include "ktask.h"
#include "ktask_priv.h"
#include "ktimer.h"
#include "ktypes.h"


/******************************************************************************/
/* Internal typedefs */

typedef struct _kmut_user _kmut_user_t; // NOLINT


/******************************************************************************/
/* Internal data structures */

struct _kmut_user {
    kmut_t *mut;
    ktask_t *task;
    bool timeout;
};


/******************************************************************************/
/* Internal functions */

static void _kmut_timeout_cb(ktimer_t *timer) // NOLINT
{
    KCRIT_BEGIN();
    _kmut_user_t *user = (_kmut_user_t *) timer->user;
    user->timeout = true;
    if (_ktask_list_remove(&user->mut->waiting, user->task)) {
        _ktask_list_add_priority(&_ktask_list, user->task);
    }
    ktask_switch();
    KCRIT_END();
}


bool _kmut_lock(kmut_t *mut) // NOLINT
{
    KCRIT_BEGIN();
    if (mut->owner == _ktask_active) {
        mut->count++;
        return true;
    } else if (mut->owner == NULL) {
        mut->owner = _ktask_active;
        mut->count = 1;
        mut->original_priority = _ktask_active->priority;
        return true;
    }
    KCRIT_END();
    return false;
}

bool _kmut_unlock(kmut_t *mut) // NOLINT
{
    KCRIT_BEGIN();
    if (mut->owner) {
        mut->count--;
        if (mut->count == 0) {
            mut->owner = NULL;
            _ktask_active->priority = mut->original_priority;
            if (_ktask_list_splice_priority(&_ktask_list, &mut->waiting)) {
                return true;
            }
        }
    }
    KCRIT_END();
    return false;
}


/******************************************************************************/
/* Public functions */

bool kmut_lock(kmut_t *mut, ktick_t ticks)
{
    KCRIT_BEGIN();
    if (mut->owner == _ktask_active) {
        mut->count++;
        return true;
    } else if (mut->owner == NULL) {
        mut->owner = _ktask_active;
        mut->count = 1;
        mut->original_priority = _ktask_active->priority;
        return true;
    } else if (ticks > 0) {
        ktimer_t timer;
        _kmut_user_t user = {
            .mut = mut,
            .task = _ktask_active,
            .timeout = false,
        };
        if (ticks != KTICK_MAX) {
            ktimer_start(&timer, ticks, false, _kmut_timeout_cb, &user);
        }
        while (mut->owner != NULL && !user.timeout) {
            ktask_t *owner = mut->owner;
            if (user.task->priority > owner->priority) {
                owner->priority = user.task->priority;
            }
            _ktask_list_add_priority(&mut->waiting, user.task);
            KCRIT_BREAK();
        }
        if (!user.timeout) {
            if (ticks != KTICK_MAX) {
                ktimer_stop(&timer);
            }
            mut->owner = user.task;
            mut->count = 1;
            mut->original_priority = user.task->priority;
            return true;
        }
    }
    KCRIT_END();
    return false;
}

void kmut_unlock(kmut_t *mut)
{
    KCRIT_BEGIN();
    if (_kmut_unlock(mut)) {
        ktask_switch();
    }
    KCRIT_END();
}
