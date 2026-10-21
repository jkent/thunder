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

.balign 2048
FUNC _early
    ldr     r5, =GPIOA_BASE
    ldr     r1, =(1 << 16)
    str     r1, [r5, #GPIO_ALTFNL]
    ldr     r6, =UART0_BASE
    ldr     r1, =UART_LCON_SYNC_PENDCLR | UART_LCON_WORD_LEN_8
    strh    r1, [r6, #UART_LCON]
    ldr     r1, =UART_UCON_TRANSMODE_INTPOLL | UART_UCON_RECVMODE_INTPOLL
    strh    r1, [r6, #UART_UCON]
    ldr     r1, =1
    strh    r1, [r6, #UART_BRD]

    mov     r0, #'^'
    bl      early_putc
    mov     r0, #'5'
    bl      early_putc
    bl      _test
END_FUNC _early

FUNC _nor_boot
    ldr     r0, =0x80000000
    add     r7, r0
    mov     r0, #'|'
    bl      early_putc
    b       .
END_FUNC _nor_boot
.ltorg

.balign 2048
FUNC _test
    mov     r0, #'+'
    bl      early_putc
    bl      early_putc
    b       .
END_FUNC _test
