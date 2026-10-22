/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once


void bch_init(void);
int bch_decode_syn(int *syn, int errloc[]);
int bch_correct(int errors, const int errloc[], void *data, void *ecc);
