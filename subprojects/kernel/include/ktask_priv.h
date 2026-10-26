/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>

#include "ktypes.h"


/******************************************************************************/
/* Internal variables */

extern ktask_t *_ktask_active; // NOLINT
extern ktask_t *_ktask_list; // NOLINT
extern bool _ktask_yield_request; // NOLINT


/******************************************************************************/
/* Internal functions */

extern void _ktask_ctx_restore(void) __attribute__((noreturn)); // NOLINT

/* Add a task to the beginning of a list. */
static inline void _ktask_list_add(ktask_t **list, ktask_t *task) // NOLINT
{
    task->parked = true;
    task->next = *list;
    *list = task;
}

/* Add a task to a list, sorted to the last of the same priority. */
static inline void _ktask_list_add_priority(ktask_t **list, ktask_t *task) // NOLINT
{
    while (*list && (*list)->priority >= task->priority) {
        list = &((*list)->next);
    }
    _ktask_list_add(list, task);
}

/* Peek at the head of a task list. */
static inline ktask_t *_ktask_list_head(ktask_t **list) // NOLINT
{
    if (!list) {
        return NULL;
    }
    return *list;
}

/* Removes and returns the first task from a list. */
static inline ktask_t *_ktask_list_pop(ktask_t **list) // NOLINT
{
    ktask_t *task = *list;
    if (task) {
        *list = task->next;
        task->next = NULL;
        task->parked = false;
    }
    return task;
}

/* Remove a task from the given list. */
static inline bool _ktask_list_remove(ktask_t **list, ktask_t *task) // NOLINT
{
    while (*list && *list != task) {
        list = &((*list)->next);
    }

    if (*list) {
        *list = task->next;
        task->next = NULL;
        task->parked = false;
        return true;
    }

    return false;
}

/* Pops tasks off src list and inserts them into dst list. Both lists must be
 * already sorted by priority. */
static inline bool _ktask_list_splice_priority(ktask_t **dst, ktask_t **src) // NOLINT
{
    bool should_switch = false;
    ktask_t *task;

    while ((task = _ktask_list_pop(src))) {
        should_switch |= (task->priority > _ktask_active->priority);
        _ktask_list_add_priority(dst, task);
        dst = &task->next;
    }

    return should_switch;
}
