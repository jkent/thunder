/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#define BCH_CODE_SIZE 7
#define BCH_NAND_XOR_VAL 0xFFF46D462A61E316ULL
#define BCH_NAND_XORL_VAL 0x2A61E316UL
#define BCH_NAND_XORH_VAL 0xFFF46D46UL

void bch_init(void);
int bch_decode_syn(int *syn, int errloc[]);
void bch_correct(int errors, const int errloc[], void *data, void *ecc);
