/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include "arm.h"
#include "lib/asm.S"
#include "mach/gpio.h"
#include "mach/uart.h"


    .text
    .thumb

FUNC early_nand_boot
    mov     r6, #0
    bl      self_relocate
    bl      clear_bss

    bl      uart_init

    mov     r0, #'&'
    bl      early_putc

    b       .
END_FUNC early_nand_boot

FUNC early_nor_boot
    /* relocate to RAM */
    mov     r6, #1
    lsl     r6, #31
    bl      self_relocate
    bl      clear_bss

    bl      uart_init

    mov     r0, #'|'
    bl      early_putc

    b       .
END_FUNC early_nor_boot

FUNC early_uart_boot
    mov     r6, #0
    bl      self_relocate
    bl      clear_bss

    bl      uart_init

    mov     r0, #'U'
    bl      early_putc

    b       .
END_FUNC early_uart_boot

LOCAL_FUNC self_relocate
/* Relocates, applies fixups, and returns to relocation with adjusted stack

Inputs:
    r6 : memory base
    r7 : memory size
Outputs:
    r6 : address of top 1 MiB DRAM
Clobbers:
    r0-r3
*/
    mov     r0, #0
    mov     r1, #1
    lsl     r1, #14
    add     r6, r7
    mov     r2, #1
    lsl     r2, #20
    sub     r6, r2
    mov     r2, r6
1:  ldmia   r0!, {r3-r4}
    stmia   r2!, {r3-r4}
    cmp     r0, r1
    blo     1b

    /* apply relocation fixups */
    ldr     r0, =__rel_dyn_start
    add     r0, r6
    ldr     r1, =__rel_dyn_end
    add     r1, r6
1:  cmp     r0, r1
    bhs     2f
    ldr     r2, [r0, #0]            /* r_offset */
    ldrb    r3, [r0, #4]            /* r_info */
    add     r0, #8
    cmp     r3, #0x17               /* R_ARM_RELATIVE */
    bne     1b
    /* *(r_offset + delta) += delta */
    add     r2, r6
    ldr     r3, [r2]
    add     r3, r6
    str     r3, [r2]
    b       1b
2:
    add     sp, r6
    add     lr, r6
    bx      lr
END_FUNC self_relocate

LOCAL_FUNC clear_bss
/* Initializes the .bss section

Inputs:
    None
Outputs:
    None
Clobbers:
    r0-r3
*/

    ldr     r0, =__bss_start
    ldr     r1, =__bss_end
    mov     r2, #0
    mov     r3, #0
1:  cmp     r0, r1
    bhs     2f
    stmia   r0!, {r2-r3}
    b       1b
2:
    mov     pc, lr
END_FUNC clear_bss

LOCAL_FUNC uart_init
/* Initialize UART 8-n-1 115200

Inputs:
    None
Outputs:
    r5 : UART0_BASE
Clobbers:
    r0
*/
    ldr     r5, =GPIOA_BASE
    ldr     r0, =(1 << 16)
    str     r0, [r5, #GPIO_ALTFNL]

    ldr     r5, =UART0_BASE
    ldr     r0, =UART_LCON_SYNC_PENDCLR | UART_LCON_WORD_LEN_8
    strh    r0, [r5, #UART_LCON]
    ldr     r0, =UART_UCON_TRANSMODE_INTPOLL | UART_UCON_RECVMODE_INTPOLL
    strh    r0, [r5, #UART_UCON]
    ldr     r0, =1
    strh    r0, [r5, #UART_BRD]
    ldr     r0, =0x272
    str     r0, [r5, #UART_CLKGEN]

    mov     pc, lr
END_FUNC uart_init
