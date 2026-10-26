/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "kcond.h"
#include "kqueue.h"
#include "ktypes.h"


void kqueue_init(kqueue_t *q, void *buf, const size_t item_size, const size_t capacity)
{
    q->buf = buf;
    q->item_size = item_size;
    q->capacity = capacity;
    atomic_init(&q->head, 0);
    atomic_init(&q->tail, 0);
}

bool kqueue_put(kqueue_t *q, const void *item)
{
    size_t current_tail = atomic_load_explicit(&q->tail, memory_order_relaxed);
    size_t current_head = atomic_load_explicit(&q->head, memory_order_acquire);

    if ((current_tail + 1) % q->capacity == current_head) {
        return false;
    }

    memcpy(q->buf + current_tail * q->item_size, item, q->item_size);
    size_t next_tail = (current_tail + 1) % q->capacity;
    atomic_store_explicit(&q->tail, next_tail, memory_order_release);

    kcond_signal(&q->cond);
    return true;
}

bool kqueue_get(kqueue_t *q, void *item, const ktick_t ticks)
{
    size_t current_head = atomic_load_explicit(&q->head, memory_order_relaxed);
    size_t current_tail = atomic_load_explicit(&q->tail, memory_order_acquire);

    if (current_head == current_tail) {
        if (ticks == 0 || !kcond_wait(&q->cond, NULL, ticks)) {
            return false;
        }
    }

    memcpy(item, q->buf + current_head * q->item_size, q->item_size);
    size_t next_head = (current_head + 1) % q->capacity;
    atomic_store_explicit(&q->head, next_head, memory_order_release);

    return true;
}
