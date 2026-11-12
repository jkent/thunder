/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once


#define SECDED_BLOCK_SIZE 256
#define SECDED_CODE_SIZE  3

void secded_init(void);
void secded_calculate(const void *data, void *ecc);
int secded_correct(void *buf, const void *ecc_read, const void *ecc_calc);
