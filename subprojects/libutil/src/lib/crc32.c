/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>

#include "../../include/lib/crc32.h"


#define CRC32_POLYNOMIAL 0xEDB88320

static uint32_t crc32_table[256];

void crc32_table_init(void)
{
    for (int i = 0; i < 256; i++) {
        uint32_t crc = i;
        for (int bit = 0; bit < 8; bit++) {
            if (crc & 1) {
                crc = (crc >> 1) ^ CRC32_POLYNOMIAL;
            } else {
                crc >>= 1;
            }
        }
        crc32_table[i] = crc;
    }
}

uint32_t crc32_init(void)
{
    return 0xFFFFFFFF;
}

uint32_t crc32_update(const uint32_t crc, const uint8_t byte)
{
	return crc32_table[(crc ^ byte) & 0xFF] ^ (crc >> 8);
}

uint32_t crc32_finalize(const uint32_t crc)
{
    return crc ^ 0xFFFFFFFF;
}
