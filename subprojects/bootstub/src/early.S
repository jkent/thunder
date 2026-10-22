/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include "arm.h"
#include "early.h"
#include "lib/asm.S"
#include "mach/gpio.h"
#include "mach/uart.h"


    .syntax unified
    .text
    .thumb

FUNC early_nand_boot
    movs    r6, #0
    bl      early_relocate
    bl      icache_enable
    bl      early_clear_bss
    bl      early_uart_init

    movs    r0, #BOOT_MODE_NAND
    movs    r1, r6
    movs    r2, r7
    bl      bootstub_main
    b       .
END_FUNC early_nand_boot

FUNC early_uart_boot
    movs    r6, #0
    bl      early_relocate
    bl      icache_enable
    bl      early_clear_bss
    bl      early_uart_init

    movs    r0, #BOOT_MODE_UART
    movs    r1, r6
    movs    r2, r7
    bl      bootstub_main
    b       .
END_FUNC early_uart_boot

FUNC early_nor_boot
    /* relocate to RAM */
    movs    r6, #1
    lsls    r6, #31
    bl      early_relocate
    bl      icache_enable
    bl      early_clear_bss
    bl      early_uart_init

    movs    r0, #BOOT_MODE_NOR
    movs    r1, r6
    movs    r2, r7
    bl      bootstub_main
    b       .
END_FUNC early_nor_boot

LOCAL_FUNC early_relocate
/* Relocates, applies fixups, and returns to relocation with adjusted stack

Inputs:
    r6 : memory base
    r7 : memory size
Outputs:
    r6 : address of top 1 MiB DRAM
Clobbers:
    r0-r3
*/
    movs    r0, #0
    movs    r1, #1
    lsls    r1, #14
    adds    r6, r7
    movs    r2, #1
    lsls    r2, #20
    subs    r6, r2
    movs    r2, r6
1:  ldmia   r0!, {r3-r4}
    stmia   r2!, {r3-r4}
    cmp     r0, r1
    blo     1b

    /* apply relocation fixups */
    ldr     r0, =__rel_dyn_start
    adds    r0, r6
    ldr     r1, =__rel_dyn_end
    adds    r1, r6
1:  cmp     r0, r1
    bhs     2f
    ldr     r2, [r0, #0]            /* r_offset */
    ldrb    r3, [r0, #4]            /* r_info */
    adds    r0, #8
    cmp     r3, #0x17               /* R_ARM_RELATIVE */
    bne     1b
    /* *(r_offset + delta) += delta */
    adds    r2, r6
    ldr     r3, [r2]
    adds    r3, r6
    str     r3, [r2]
    b       1b
2:
    add     sp, r6
    add     lr, r6
    bx      lr
END_FUNC early_relocate

LOCAL_FUNC early_clear_bss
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
    movs    r2, #0
    movs    r3, #0
1:  cmp     r0, r1
    bhs     2f
    stmia   r0!, {r2-r3}
    b       1b
2:
    mov     pc, lr
END_FUNC early_clear_bss

LOCAL_FUNC early_uart_init
/* Initialize UART 8-n-1 115200

Inputs:
    None
Outputs:
    None
Clobbers:
    r0
*/
    push    {r5, lr}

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

    pop     {r5, pc}
END_FUNC early_uart_init

FUNC early_puts
/* Print a character string

Inputs:
    r0 : null terminated string
Outputs:
    None
Clobbers:
    r0-r1
*/
    push    {lr}
    movs    r1, r0

1:  ldrb    r0, [r1]
    cmp     r0, #0
    beq     2f
    adds    r1, #1
    bl      early_putc
    b       1b

2:  pop     {pc}
END_FUNC early_puts
