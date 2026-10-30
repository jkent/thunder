/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include "arm.h"
#include "entry.h"
#include "lib/asm.S"
#include "mach/mcuy.h"

    .syntax unified
    .text
    .arm

    .macro relocate
1:      adr     r0, 1b                  /* runtime */
        ldr     r1, =1b                 /* link */
        sub     r2, r0, r1              /* link delta (runtime - link) */

        /* Get original base */
        ldr     r3, =__binary_start
        add     r3, r3, r2
        mov     r6, r3
        ldr     r4, =__binary_end
        add     r4, r4, r2

        /* Get new base and calculate relocation */
        mov     r5, #32                 /* get memory size in MiB */
        sub     r5, r5, #WORKING_SIZE   /* subtract for working size (in MiB) */
        lsl     r5, r5, #20             /* convert value to bytes */
        sub     r6, r5, r6              /* relocation (new_base - original_base) */

        /* Relocate */
2:      cmp     r3, r4
        bge     3f
        ldmia   r3!, {r0, r1}
        stmia   r5!, {r0, r1}
        b       2b

        /* Branch to relocation */
3:      mcr     p15, 0, r0, c7, c10, 4  /* drain write buffer */
        adr     r0, 4f
        add     r0, r0, r6
        bx      r0
4:
    .endm

    .macro apply_fixups
1:      adr     r0, 1b                  /* runtime */
        ldr     r1, =1b                 /* link */
        sub     r2, r0, r1              /* delta (runtime - link) */

        /* Do nothing if delta is zero */
        cmp     r2, #0
        beq     3f

        /* Get fixed up symbols */
        ldr     r3, =__rel_dyn_start
        add     r3, r3, r2
        ldr     r4, =__rel_dyn_end
        add     r4, r4, r2

        /* Relocation loop */
2:      cmp     r3, r4
        bge     3f

        ldr     r0, [r3], #4            /* r_offset */
        ldr     r1, [r3], #4            /* r_info */
        and     r1, r1, #0xff
        cmp     r1, #0x17               /* R_ARM_RELATIVE */
        bne     2b

        /* *(r_offset + delta) += delta */
        add     r5, r0, r2
        ldr     r6, [r5]
        add     r6, r6, r2
        str     r6, [r5]
        b       2b

        /* Done */
3:      mcr     p15, 0, r0, c7, c10, 4  /* drain write buffer */
    .endm

    .macro clear_bss
        ldr     r0, =__bss_start
        ldr     r1, =__bss_end
        mov     r2, #0
        mov     r3, #0
1:      cmp     r0, r1
        bge     2f
        stmia   r0!, {r2, r3}
        b       1b
2:
    .endm

DATA entry_info section=.bss align=4
    .word   0   /* memory base */
    .word   0   /* memory size */
    .word   0   /* thunder base */
    .word   0   /* thunder size */
END_DATA entry_info

    .macro detect_entry_info
1:      adr     r0, 1b
        and     r0, #1<<31

        ldr     r1, =MCUY_BASE
        ldr     r1, [r1, #MCUY_CFG]
        and     r2, r1, #3
        add     r2, #20
        tst     r1, #BIT(3)
        addeq   r2, #1
        mov     r1, #BIT(3)
        lsl     r1, r2

        mov     r3, #WORKING_SIZE
        lsl     r3, #20
        add     r2, r0, r1
        sub     r2, r3

        ldr     r12, =entry_info
        str     r0, [r12, #0]
        str     r1, [r12, #4]
        str     r2, [r12, #8]
        str     r3, [r12, #12]
    .endm

    .macro setup_stacks
        msr     cpsr_c, #(MODE_IRQ | CPSR_I | CPSR_F)
        ldr     sp, =__stack
        msr     cpsr_c, #(MODE_FIQ | CPSR_I | CPSR_F)
        ldr     sp, =__stack - 0x2000
        msr     cpsr_c, #(MODE_ABT | CPSR_I | CPSR_F)
        ldr     sp, =__stack - 0x4000
        msr     cpsr_c, #(MODE_UND | CPSR_I | CPSR_F)
        ldr     sp, =__stack - 0x6000
        msr     cpsr_c, #(MODE_SVC | CPSR_I | CPSR_F)
        ldr     sp, =__stack - 0x8000
    .endm

    .macro clear_faults
        mov     r0, #0
        mcr     p15, 0, r0, c5, c0, 0 // dfsr
        mcr     p15, 0, r0, c5, c0, 1 // ifsr
        mcr     p15, 0, r0, c6, c0, 0 // dfar
    .endm

    .macro call_constructors
        ldr     r4, =__init_array_start
        ldr     r5, =__init_array_end
1:      cmp     r4, r5
        bge     2f
        ldr     r0, [r4], #4
        blx     r0
        b       1b
2:
    .endm

FUNC _start
    b   _entry
END_FUNC _start

DATA binary_header
    .word   0   /* binary size */
END_DATA binary_header

FUNC _entry
    /* SVC mode with IRQ/FIQ disabled */
    msr     cpsr_c, #(MODE_SVC | CPSR_I | CPSR_F)

    /* initaliaze sctlr */
    mov     r0, #0x00050000
    mcr     p15, 0, r0, c1, c0, 0 // sctlr

    relocate
    bl      icache_enable
    apply_fixups
    clear_bss
    detect_entry_info
    setup_stacks
    clear_faults
    call_constructors

    bl      _init
    mov     r0, #0
    mov     r1, #0
    bl      main
    b       .
END_FUNC _entry
