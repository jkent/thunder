/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <stdint.h>

#include "kcond.h"
#include "kcrit.h"
#include "kmut.h"
#include "ksem.h"
#include "ktask.h"
#include "ktypes.h"


/******************************************************************************/
/* Internal functions */

void ksem_give_isr(ksem_t *sem)
{
    if (sem->count < sem->max) {
        sem->count++;
    }
    kcond_signal(&sem->cond);
}

void ksem_give(ksem_t *sem)
{
    kmut_lock(&sem->mut, KTICK_MAX);
    ksem_give_isr(sem);
    kmut_unlock(&sem->mut);
}

bool ksem_take(ksem_t *sem, const ktick_t ticks)
{
    bool result = true;

    kmut_lock(&sem->mut, KTICK_MAX);
    if (sem->count == 0) {
        if (ticks == 0 || !kcond_wait(&sem->cond, &sem->mut, ticks)) {
            result = false;
        }
    }
    if (result) {
        sem->count--;
    }
    kmut_unlock(&sem->mut);
    return result;
}
