/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stddef.h>
#include <stdint.h>

#include "lib/secded.h"


static uint8_t parity_table[256];

void secded_init(void)
{
    parity_table[0] = 0;
    for (int i = 0; i < sizeof(parity_table); i++) {
        parity_table[i] = parity_table[i >> 1] ^ (i & 1);
    }
}

void secded_calculate(const void *buf, void *ecc)
{
    const uint8_t *data = buf;
    uint8_t cp = 0, *pecc = ecc;    
    uint8_t c_even = 0, c_odd = 0;
    uint8_t r_even = 0, r_odd = 0;

    for (int i = 0; i < SECDED_BLOCK_SIZE; i++) {
        cp ^= data[i];
        if (parity_table[data[i]]) {
            r_even ^= ~i;
            r_odd ^= i;
        }
    }
    
    if (parity_table[cp & 0x55]) c_even |= 0x01;
    if (parity_table[cp & 0xAA]) c_odd  |= 0x01;
    if (parity_table[cp & 0x33]) c_even |= 0x02;
    if (parity_table[cp & 0xCC]) c_odd  |= 0x02;
    if (parity_table[cp & 0x0F]) c_even |= 0x04;
    if (parity_table[cp & 0xF0]) c_odd  |= 0x04;

    pecc[0] = ~( ((r_even & 0x10) >> 4) |
                 ((r_odd  & 0x10) >> 3) |
                 ((r_even & 0x20) >> 3) |
                 ((r_odd  & 0x20) >> 2) |
                 ((r_even & 0x40) >> 2) |
                 ((r_odd  & 0x40) >> 1) |
                 ((r_even & 0x80) >> 1) |
                 ((r_odd  & 0x80) >> 0) ); 

    pecc[1] = ~( ((r_even & 0x01) << 0) |
                 ((r_odd  & 0x01) << 1) |
                 ((r_even & 0x02) << 1) |
                 ((r_odd  & 0x02) << 2) |
                 ((r_even & 0x04) << 2) |
                 ((r_odd  & 0x04) << 3) |
                 ((r_even & 0x08) << 3) |
                 ((r_odd  & 0x08) << 4) );

    pecc[2] = ~( ((c_even & 0x01) << 2) |
                 ((c_odd  & 0x01) << 3) |
                 ((c_even & 0x02) << 3) |
                 ((c_odd  & 0x02) << 4) |
                 ((c_even & 0x04) << 4) |
                 ((c_odd  & 0x04) << 5) );
}

int secded_correct(void *buf, const void *ecc_read, const void *ecc_calc)
{
    uint8_t *data = buf;
    const uint8_t *ecc1 = ecc_read, *ecc2 = ecc_calc;
    uint32_t syndrome = 0;

    // calculate syndrome    
    for (int i = 0; i < 3; i++) {
        syndrome |= (ecc1[i] ^ ecc2[i]) << (i * 8);
    }

    // no syndrome? no errors!
    if (syndrome == 0) {
        return 0;
    }

    // get the bit population
    int population = __builtin_popcount(syndrome);

    // single bit error?
    if (population == 11) {
        uint8_t byte_addr = 0;
        uint8_t bit_addr = 0;

        if (syndrome & 0x000200) byte_addr |= 0x01;
        if (syndrome & 0x000800) byte_addr |= 0x02;
        if (syndrome & 0x002000) byte_addr |= 0x04;
        if (syndrome & 0x008000) byte_addr |= 0x08;
        if (syndrome & 0x000002) byte_addr |= 0x10;
        if (syndrome & 0x000008) byte_addr |= 0x20;
        if (syndrome & 0x000020) byte_addr |= 0x40;
        if (syndrome & 0x000080) byte_addr |= 0x80;
        if (syndrome & 0x080000) bit_addr  |= 0x01;
        if (syndrome & 0x200000) bit_addr  |= 0x02;
        if (syndrome & 0x800000) bit_addr  |= 0x04;

        // correct bit flip
        data[byte_addr] ^= (1 << bit_addr);
        return 1; 
    }

    // error in ecc?
    if (population == 1) {
        return 2;
    } 

    // not correctable
    return -1;
}
