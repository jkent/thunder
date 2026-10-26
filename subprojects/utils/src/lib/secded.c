/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdint.h>

#include "../../include/lib/secded.h"


// Extracts data from a 64-bit SECDED codeword back into 56 bits of data
uint64_t secded_extract_data(const uint64_t codeword) {
    uint64_t data = 0;
    int data_idx = 0;

    // Skip bit 0 (overall parity). Data bits sit at positions that are NOT powers of 2.
    for (int i = 1; i < 64; i++) {
        if ((i & (i - 1)) != 0) { // Not a power of 2
            if ((codeword >> i) & 1) {
                data |= ((uint64_t)1 << data_idx);
            }
            data_idx++;
        }
    }
    return data;
}

// Encodes 56 bits of data into a 64-bit SECDED codeword
uint64_t secded_encode(const uint64_t data) {
    uint64_t codeword = 0;
    int data_idx = 0;

    // Step 1: Map 56 data bits into non-parity positions (not powers of 2)
    for (int i = 1; i < 64; i++) {
        if ((i & (i - 1)) != 0) { // Not a power of 2
            if ((data >> data_idx) & 1) {
                codeword |= ((uint64_t)1 << i);
            }
            data_idx++;
        }
    }

    // Step 2: Compute Hamming parity bits (positions 1, 2, 4, 8, 16, 32)
    for (int p = 0; p < 6; p++) {
        int parity_pos = 1 << p;
        int parity_bit = 0;
        for (int i = 1; i < 64; i++) {
            if (i & parity_pos) {
                parity_bit ^= (int) (codeword >> i) & 1;
            }
        }
        if (parity_bit) {
            codeword |= ((uint64_t)1 << parity_pos);
        }
    }

    // Step 3: Compute global parity over bits 1-63 and store in bit 0
    int global_parity = 0;
    for (int i = 1; i < 64; i++) {
        global_parity ^= (int) (codeword >> i) & 1;
    }
    if (global_parity) {
        codeword |= (uint64_t)1;
    }

    return codeword;
}

// Decodes, checks, and fixes errors in a 64-bit SECDED codeword
int secded_decode(uint64_t *codeword) {
    int syndrome = 0;
    int actual_global_parity = 0;

    // Step 1: Compute syndrome (XOR sum of all positions where bit is 1)
    for (int i = 1; i < 64; i++) {
        if ((*codeword >> i) & 1) {
            syndrome ^= i;
        }
    }

    // Step 2: Compute the total parity of the entire 64-bit block
    for (int i = 0; i < 64; i++) {
        actual_global_parity ^= (int) (*codeword >> i) & 1;
    }

    // Step 3: SECDED Error Logic evaluation
    if (syndrome == 0 && actual_global_parity == 0) {
        // No errors detected
        return 0;
    }
    else if (syndrome != 0 && actual_global_parity != 0) {
        // Single bit error detected: Syndrome points directly to the corrupt bit
        *codeword ^= ((uint64_t)1 << syndrome); // Flip it back
        return 1;
    }
    else if (syndrome != 0 && actual_global_parity == 0) {
        // Double bit error detected: Parity matches but syndrome is non-zero
        return -1;
    }
    else {
        // syndrome == 0 && actual_global_parity != 0 (Bit 0 itself is corrupted)
        *codeword ^= (uint64_t)1;
        return 1;
    }
}


#if 0
// Extracts data from a 64-bit codeword back into 56 bits of data
uint64_t secded_extract_data(uint64_t codeword)
{
    uint64_t data = 0;
    int data_idx = 0;
    
    // Skip bit 0 (overall parity)
    for (int i = 1; i < 64; i++) {
        if ((i & (i - 1)) != 0) { // Not a power of 2
            if ((codeword >> i) & 1ULL) {
                data |= 1ULL << data_idx;
            }
            data_idx++;
        }
    }
    return data;
}

// Encodes 56 bits of data into a 64-bit codeword
uint64_t secded_encode(uint64_t data)
{
    uint64_t codeword = 0;
    int data_idx = 0;

    // Map 56 data bits into non-parity positions
    for (int i = 1; i < 64; i++) {
        if ((i & (i - 1)) != 0) { // Not a power of 2
            if ((data >> data_idx) & 1) {
                codeword |= 1ULL << i;
            }
            data_idx++;
        }
    }

    // Compute Hamming parity bits
    for (int p = 0; p < 6; p++) {
        int parity_pos = 1 << p;
        int parity_bit = 0;
        for (int i = 1; i < 64; i++) {
            if (i & parity_pos) {
                parity_bit ^= (codeword >> i) & 1ULL;
            }
        }
        if (parity_bit) {
            codeword |= 1ULL << parity_pos;
        }
    }

    // Compute global parity
    int global_parity = 0;
    for (int i = 1; i < 64; i++) {
        global_parity ^= (codeword >> i) & 1ULL;
    }
    if (global_parity) {
        codeword |= 1ULL;
    }

    return codeword;
}

// Decodes, checks, and fixes errors in a 64-bit SECDED codeword
int secded_decode(uint64_t *codeword)
{
    int syndrome = 0;
    int actual_global_parity = 0;

    // Compute syndrome
    for (int i = 1; i < 64; i++) {
        if ((*codeword >> i) & 1ULL) {
            syndrome ^= i;
        }
    }

    // Compute the total parity
    for (int i = 0; i < 64; i++) {
        actual_global_parity ^= (*codeword >> i) & 1ULL;
    }

    if (syndrome == 0 && actual_global_parity == 0) {
        // No errors detected
        return 0; 
    } else if (syndrome == 0 && actual_global_parity != 0) {
        // Parity bit is corrupted
        *codeword ^= 1ULL; 
        return 1;
    } else if (syndrome != 0 && actual_global_parity != 0) {
        // Single bit error detected
        *codeword ^= 1ULL << syndrome;
        return 1;
    } else {
        // Double bit error detected
        return -1; 
    }
}
#endif
