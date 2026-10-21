/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include "arm.h"
#include "lib/asm.S"
#include "mach/alive.h"
#include "mach/dma.h"
#include "mach/gpio.h"
#include "mach/mcus.h"
#include "mach/mcuy.h"
#include "mach/uart.h"


    .text
    .arm

FUNC _start
    b       begin
wBinarySize:
    .word   __binary_end
begin:
    /* switch to SVC mode with IRQs and FIQs disabled */
    msr     cpsr, #(MODE_SVC | CPSR_I | CPSR_F)

    /* initalize sctlr */
    mov     r0, #0x00050000
    mcr     p15, 0, r0, c1, c0, 0

    /* detect SIZE and store base */
    ldr     r0, =MCUY_BASE
    ldr     r0, [r0, #MCUY_CFG]
    and     r1, r0, #3
    add     r1, #20
    tst     r0, #BIT(3)
    addeq   r1, #1
    mov     r0, #BIT(3)
    lsl     r7, r0, r1
    sub     r7, #(1 << 20)

    /* setup SVC stack, invalid if we're running from NOR */
    ldr     r0, =__stack
    add     sp, r0, r7

    /* switch to Thumb */
    adr     r0, 1f + 1
    bx      r0
1:  .thumb

    /* latch power */
    ldr     r0, =ALIVE_BASE
    mov     r1, #ALIVE_PWRGATE_NPOWERGATING
    str     r1, [r0, #ALIVE_PWRGATE]
    mov     r3, #0
    str     r3, [r0, #ALIVE_GPIORST]
    mov     r2, #ALIVE_GPIO_VDDPWRON
    str     r2, [r0, #ALIVE_GPIOSET]
    str     r3, [r0, #ALIVE_PWRGATE]

    /* detect NOR and jump into early.S */
    mov     r0, #0
    str     r0, [r0]
    ldr     r1, [r0]
    cmp     r0, r1
    beq     1f
    bl      _nor_boot

1:  /* self-relocate and end address in r5 */
    ldr     r6, =DMA0_BASE
    mov     r0, #0
    mov     r1, r7
    ldr     r5, [r6, #DMA_DSTADDR]
    add     r5, r7
1:  ldmia   r0!, {r3, r4}
    stmia   r1!, {r3, r4}
    cmp     r1, r5
    blo     1b

    /* jump to relocation */
    adr     r0, 1f
    add     r0, #5
1:  add     r0, r7
    bx      r0

    /* check if we're UART or NAND boot */
    ldr     r6, =MCUS_BASE
    ldr     r0, [r6, #MCUS_NFCONTROL]
    ldr     r1, =MCUS_NFCONTROL_NFBOOTENB
    tst     r0, r1
    beq     uart_boot

nand_boot:
    mov     r0, #1
    ldr     r1, [r7, #wBinarySize - _start]
    add     r1, r7
1:  cmp     r5, r1
    bhs     1f
    bl      nand_read_page
    add     r0, #1
    b       1b

1:  /* jump into early.S */
    b       _early

uart_boot:
    /* enable TX and RX */
    ldr     r6, =GPIOA_BASE
    ldr     r1, =(1 << 16)
    str     r1, [r6, #GPIO_ALTFNL]
    ldr     r6, =UART0_BASE
    ldr     r1, =UART_UCON_TRANSMODE_INTPOLL | UART_UCON_RECVMODE_INTPOLL
    strh    r1, [r6, #UART_UCON]

    mov     r0, #'U'
    bl      early_putc

    /* switch to 115200 baud */
    mov     r0, #1
    str     r0, [r6, #UART_BRD]

uart_loop:
    bl      early_getc

    /* command to switch to 1.5 megabaud */
    cmp     r0, #'+'
    bne     1f
    ldr     r1, =0x70
    str     r1, [r6, #UART_CLKGEN]
    b       uart_loop

1:  /* command to switch to 115200 baud */
    cmp     r0, #'-'
    bne     1f
    ldr     r1, =0x272
    str     r1, [r6, #UART_CLKGEN]
    b       uart_loop

1:  /* command to query ok */
    cmp     r0, #'?'
    bne     1f
    mov     r0, #'!'
    bl      early_putc
    b       uart_loop

1:  /* command to send a chunk of data */
    cmp     r0, #'c'
    bne     1f
    bl      early_get16
    mov     r3, r5
    add     r3, r0
    add     r3, #1
2:  bl      early_getc
    strb    r0, [r5]
    add     r5, #1
    cmp     r5, r3
    blo     2b
    b     uart_loop

1:  /* command to exit loop and run */
    cmp     r0, #'r'
    bne     uart_loop

    /* jump into early.S */
    b       _early
END_FUNC _start

FUNC early_getc
/*
    Inputs:
        r6 : UART_BASE
    Outputs:
        r0 : rx byte
    Clobbers:
        None
*/
    push    {r4-r5, lr}
    ldr     r4, =UART_TRSTATUS_RXREADY
1:  ldr     r5, [r6, #UART_TRSTATUS]
    tst     r4, r5
    beq     1b
    mov     r4, #UART_RHB
    ldrb    r0, [r6, r4]
    pop     {r4-r5, pc}
END_FUNC early_getc

FUNC early_putc
/*
    Inputs:
        r0 : tx byte
        r6 : UART_BASE
    Outputs:
        None
    Clobbers:
        None
*/
    push    {r4-r5, lr}
    strb    r0, [r6, #UART_THB]
    ldr     r4, =UART_TRSTATUS_TXDONE
1:  ldr     r5, [r6, #UART_TRSTATUS]
    tst     r4, r5
    beq     1b
    pop     {r4-r5, pc}
END_FUNC early_putc

LOCAL_FUNC early_get16
/*
    Inputs:
        r6 : UART_BASE
    Outputs:
        r0
    Clobbers:
        None
*/
    push    {r4, lr}
    bl      early_getc
    mov     r4, r0
    bl      early_getc
    lsl     r0, #8
    orr     r0, r4
    pop     {r4, pc}
END_FUNC early_get16

LOCAL_FUNC nand_wait_ready
/*
    Inputs:
        r4 : MCUS_BASE
    Outputs:
        None
    Clobbers:
        r0-r1
*/
    push    {r6, lr}

    /* delay loop */
    mov     r0, #200
1:  sub     r0, #1
    cmp     r0, #0
    bne     1b

    /* wait for ready */
1:  ldr     r1, [r4, #MCUS_NFCONTROL]
    ldr     r0, =MCUS_NFCONTROL_RNB
    tst     r1, r0
    beq     1b

    pop     {r6, pc}
END_FUNC nand_wait_ready

LOCAL_FUNC nand_read_page
/*
Inputs:
    r0 : page number
    r5 : address ptr
Outputs:
    r5 : address ptr
Clobbers:
    r2-r4
*/
    push    {r0-r1, r6, lr}

    ldr     r4, =MCUS_BASE
    ldr     r3, [r4, #MCUS_NFCONTROL]

    ldr     r6, =NAND_BASE
    mov     r1, #0
    strb    r1, [r6, #NAND_CMD]
    strb    r1, [r6, #NAND_ADDR]
    mov     r2, #BIT(4)
    tst     r3, r2
    beq     1f  // is small block?

    strb    r1, [r6, #NAND_ADDR]

1:  strb    r0, [r6, #NAND_ADDR]
    lsr     r0, #8
    strb    r0, [r6, #NAND_ADDR]
    mov     r2, #BIT(3)
    tst     r3, r2
    beq     1f  // no extra row cycle?

    lsr     r0, #8
    strb    r0, [r6, #NAND_ADDR]

1:  mov     r2, #BIT(4)
    tst     r3, r2
    ldr     r3, =0x200
    beq     1f  // is small block?

    ldr     r3, =0x800
    mov     r1, #0x30
    strb    r1, [r6, #NAND_CMD]

1:  bl      nand_wait_ready

1:  ldr     r1, [r6, #NAND_DATA]
    str     r1, [r5]
    add     r5, #4
    sub     r3, #4
    cmp     r3, #0
    bne     1b

    pop     {r0-r1, r6, pc}
END_FUNC nand_read_page
