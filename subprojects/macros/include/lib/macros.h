/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#if !defined(__ASSEMBLER__) && !defined(__LINKER__)

#define COUNTOF(x) (sizeof(x) / sizeof(*(x)))

#define MIN(a, b) ({ \
    __typeof__(a) _a = a; \
    __typeof__(b) _b = b; \
    (_a < _b) ? _a : _b; \
})

#define MAX(a, b) ({ \
    __typeof__(a) _a = a; \
    __typeof__(b) _b = b; \
    (_a > _b) ? _a : _b; \
})

#define CLAMP(a, b, c) ({ \
    MIN(MAX(a, b), c); \
})

#define ABS(a) ({ \
    __typeof__(a) _a = a; \
    (_a < 0) ? -_a : _a; \
})

#define DIV_ROUND_UP(a, b) ({ \
    __typeof__(a) _a = a; \
    __typeof__(b) _b = b; \
    (_a + _b - 1) / _b; \
})

# define U_(_x)     (_x##U)
# define U(_x)      U_(_x)
# define UL_(_x)    (_x##UL)
# define UL(_x)     UL_(_x)
# define ULL_(_x)   (_x##ULL)
# define ULL(_x)    ULL_(_x)
# define L_(_x)     (_x##L)
# define L(_x)      L_(_x)
# define LL_(_x)    (_x##LL)
# define LL(_x)     LL_(_x)

#define likely(x)   __builtin_expect(!!(x), 1)
#define unlikely(x) __builtin_expect(!!(x), 0)

#else

# define U(_x)      (_x)
# define UL(_x)     (_x)
# define ULL(_x)    (_x)
# define L(_x)      (_x)
# define LL(_x)     (_x)

#endif

#define BIT32(x) (UL(1) << (x))
#define BIT64(x) (ULL(1) << (x))
#define BIT(x) BIT32(x)

#define GENMASK32(h, l) ((UINT32_C(0xffffffff) << (l)) & (UINT32_C(0xffffffff) >> (32 - 1 - (h))))
#define GENMASK64(h, l) (((~UINT64_C(0)) << (l)) & (~UINT64_C(0) >> (64 - 1 - (h))))
#define GENMASK(h, l) GENMASK32(h, l)

#define PASTE(a, b) a ## b
#define CONCAT(a, b) PASTE(a, b)

#define SZ_1K (1024)
#define SZ_4K (4 * SZ_1K)
#define SZ_1M (1024 * SZ_1K)
#define SZ_1G (1024 * SZ_1M)
