/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "ktypes.h"

#include "arm.h"
#include "driver/irq.h"
#include "driver/uart.h"


static void kctx_dump(const kctx_t *ctx, int pc_offset)
{
    const uint32_t dfsr = get_dfsr();
    const uint32_t ifsr = get_ifsr();
    const uint32_t dfar = get_dfar();

    set_dfsr(0);
    set_ifsr(0);
    set_dfar(0);

    uart0_puts("    R0: "); uart0_hex(8, ctx->r0  );
    uart0_puts("    R4: "); uart0_hex(8, ctx->r4  );
    uart0_puts("    R8: "); uart0_hex(8, ctx->r8  );
    uart0_puts("   R12: "); uart0_hex(8, ctx->r12 ); uart0_puts("\r\n");

    uart0_puts("    R1: "); uart0_hex(8, ctx->r1  );
    uart0_puts("    R5: "); uart0_hex(8, ctx->r5  );
    uart0_puts("    R9: "); uart0_hex(8, ctx->r9  );
    uart0_puts("    SP: "); uart0_hex(8, ctx->sp  ); uart0_puts("\r\n");

    uart0_puts("    R2: "); uart0_hex(8, ctx->r2  );
    uart0_puts("    R6: "); uart0_hex(8, ctx->r6  );
    uart0_puts("   R10: "); uart0_hex(8, ctx->r10 );
    uart0_puts("    LR: "); uart0_hex(8, ctx->lr  ); uart0_puts("\r\n");

    uart0_puts("    R3: "); uart0_hex(8, ctx->r3  );
    uart0_puts("    R7: "); uart0_hex(8, ctx->r7  );
    uart0_puts("   R11: "); uart0_hex(8, ctx->r11 );
    uart0_puts("    PC: "); uart0_hex(8, ctx->pc + pc_offset); uart0_puts("\r\n");

    uart0_puts("  SPSR: "); uart0_hex(8, ctx->spsr);
    uart0_puts("  DFSR: "); uart0_hex(8, dfsr     );
    uart0_puts("  IFSR: "); uart0_hex(8, ifsr     );
    uart0_puts("  DFAR: "); uart0_hex(8, dfar     ); uart0_puts("\r\n");
}

__attribute__((weak))
// ReSharper disable once CppUseInternalLinkage
void und_handler(const kctx_t *ctx, const uint32_t instruction, const uint32_t spsr)
{
    if (spsr & 0x20) {
        uart0_puts("UND: "); uart0_hex(4, instruction); uart0_puts("\r\n");
        kctx_dump(ctx, -6);
    } else {
        uart0_puts("UND: "); uart0_hex(8, instruction); uart0_puts("\r\n");
        kctx_dump(ctx, -8);
    }
}

__attribute__((weak))
// ReSharper disable once CppUseInternalLinkage
void swi_handler(const kctx_t *ctx, const int swi, const uint32_t spsr)
{
    if (spsr & 0x20) {
        uart0_puts("SWI #0x"); uart0_hex(2, swi), uart0_puts("\r\n");
        kctx_dump(ctx, -6);
    } else {
        uart0_puts("SWI #0x"); uart0_hex(8, swi), uart0_puts("\r\n");
        kctx_dump(ctx, -8);
    }
}

__attribute__((weak))
// ReSharper disable once CppUseInternalLinkage
void pabort_handler(const kctx_t *ctx)
{
    uart0_puts("Prefetch abort\r\n");
    kctx_dump(ctx, 0);
}

__attribute__((weak))
// ReSharper disable once CppUseInternalLinkage
void dabort_handler(const kctx_t *ctx)
{
    uart0_puts("Data abort\r\n");
    kctx_dump(ctx, -4);
}

__attribute__((weak))
// ReSharper disable once CppUseInternalLinkage
void irq_handler(kctx_t *ctx)
{
    _irq_context = true;
    irq_dispatcher();
    _irq_context = false;
}
