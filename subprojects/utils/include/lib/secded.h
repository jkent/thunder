/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdint.h>


uint64_t secded_extract_data(uint64_t codeword);
uint64_t secded_encode(uint64_t data);
int secded_decode(uint64_t *codeword);
