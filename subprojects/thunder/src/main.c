/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdlib.h>
#include <stdio.h>

#include "kernel.h"


extern void register_menu_task(void);

int main(void) {
    register_menu_task();
    ktask_start();
    return 0;
}
