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


    .syntax unified
    .text
    .arm

FUNC _start
    /* switch to SVC mode with IRQs and FIQs disabled */
    msr     cpsr, #(MODE_SVC | CPSR_I | CPSR_F)

    /* initalize sctlr */
    mov     r0, #0x00050000
    mcr     p15, 0, r0, c1, c0, 0

    /* detect DRAM size and store in r7 */
    ldr     r0, =MCUY_BASE
    ldr     r0, [r0, #MCUY_CFG]
    and     r1, r0, #3
    add     r1, #20
    tst     r0, #BIT(3)
    addeq   r1, #1
    mov     r0, #BIT(3)
    lsl     r7, r0, r1

    /* setup SVC stack, invalid if we're running from NOR */
    ldr     sp, =__stack

    /* switch to Thumb */
    adr     r0, 1f + 1
    bx      r0
1:  .thumb

    /* latch power */
    ldr     r0, =ALIVE_BASE
    movs    r1, #ALIVE_PWRGATE_NPOWERGATING
    str     r1, [r0, #ALIVE_PWRGATE]
    movs    r3, #0
    str     r3, [r0, #ALIVE_GPIORST]
    movs    r2, #ALIVE_GPIO_VDDPWRON
    str     r2, [r0, #ALIVE_GPIOSET]
    str     r3, [r0, #ALIVE_PWRGATE]

    /* detect NOR and jump into early.S */
    movs    r0, #0
    ldr     r2, [r0]
    str     r0, [r0]
    ldr     r1, [r0]
    str     r2, [r0]
    cmp     r0, r1
    beq     1f
    bl      early_nor_boot

1:  /* get end address and store in r6 */
    ldr     r0, =DMA0_BASE
    ldr     r6, [r0, #DMA_DSTADDR]

    /* check if we're UART or NAND boot */
    ldr     r5, =MCUS_BASE
    ldr     r0, [r5, #MCUS_NFCONTROL]
    movs    r1, #MCUS_NFCONTROL_NFBOOTENB
    tst     r0, r1
    beq     uart_boot

nand_boot:
    movs    r0, #1
    lsls    r1, r0, #14
    movs    r4, #0xAC
    lsls    r4, #24 /* NAND_BASE */
1:  cmp     r1, r6
    blo     1f
    bl      nand_read_page
    adds    r0, #1
    b       1b

1:  /* jump into early.S */
    bl      early_nand_boot

uart_boot:
    /* enable TX andf RX */
    ldr     r5, =GPIOA_BASE
    movs    r1, #1
    lsls    r1, #16
    str     r1, [r5, #GPIO_ALTFNL]
    ldr     r5, =UART0_BASE
    ldr     r1, =UART_UCON_TRANSMODE_INTPOLL | UART_UCON_RECVMODE_INTPOLL
    strh    r1, [r5, #UART_UCON]

    movs    r0, #'U'
    bl      early_putc

    /* switch to 115200 baud */
    movs    r0, #1
    str     r0, [r5, #UART_BRD]

uart_loop:
    bl      early_getc

    /* command to switch to 1.5 megabaud */
    cmp     r0, #'+'
    bne     1f
    movs    r0, #0x70
    str     r0, [r5, #UART_CLKGEN]
    b       uart_loop

1:  /* command to switch to 115200 baud */
    cmp     r0, #'-'
    bne     1f
    ldr     r0, =0x272
    str     r0, [r5, #UART_CLKGEN]
    b       uart_loop

1:  /* command to query ok */
    cmp     r0, #'?'
    bne     1f
    movs    r0, #'!'
    bl      early_putc
    b       uart_loop

1:  /* command to send a chunk of data */
    cmp     r0, #'c'
    bne     1f
    bl      early_get16
    adds    r0, #1
    adds    r1, r0, r6
    movs    r2, r6
    movs    r3, r0
2:  bl      early_getc
    strb    r0, [r6]
    adds    r6, #1
    cmp     r6, r1
    blo     2b

    movs    r0, r2
    movs    r1, r3
    movs    r2, #0
    bl      early_crc32
    bl      early_putc
    lsrs    r0, #8
    bl      early_putc
    lsrs    r0, #8
    bl      early_putc
    lsrs    r0, #8
    bl      early_putc

    b       uart_loop

1:  /* command to boot nand */
    cmp     r0, #'n'
    bne     1f
    b       nand_boot

1:  /* command to exit loop and run */
    cmp     r0, #'r'
    bne     uart_loop

    /* jump into early.S */
    bl      early_uart_boot
END_FUNC _start

FUNC early_getc
/* Blocking read character from UART

Inputs:
    r5 : UART_BASE
Outputs:
    r0 : rx byte
Clobbers:
    None
*/
    push    {r1-r2, lr}
    movs    r1, #UART_TRSTATUS_RXREADY
1:  ldr     r2, [r5, #UART_TRSTATUS]
    tst     r1, r2
    beq     1b
    ldrb    r0, [r5, #UART_RHB]
    pop     {r1-r2, pc}
END_FUNC early_getc

FUNC early_putc
/* Blocking write character to UART

Inputs:
    r0 : tx byte
    r5 : UART_BASE
Outputs:
    None
Clobbers:
    None
*/
    push    {r1-r2, lr}
    strb    r0, [r5, #UART_THB]
    movs    r1, #UART_TRSTATUS_TXDONE
1:  ldr     r2, [r5, #UART_TRSTATUS]
    tst     r1, r2
    beq     1b
    pop     {r1-r2, pc}
END_FUNC early_putc

LOCAL_FUNC early_get16
/* Blocking read u16le from UART

Inputs:
    r5 : UART_BASE
Outputs:
    r0 : value
Clobbers:
    None
*/
    push    {r1, lr}
    bl      early_getc
    movs    r1, r0
    bl      early_getc
    lsls    r0, #8
    orrs    r0, r1
    pop     {r1, pc}
END_FUNC early_get16

LOCAL_FUNC nand_wait_ready
/* Wait until NAND is ready

Inputs:
    r5 : MCUS_BASE
Outputs:
    None
Clobbers:
    r0-r1
*/
    /* delay loop */
    movs    r0, #100
1:  subs    r0, #1
    bne     1b

    /* wait for ready */
    movs    r0, #1
    lsls    r0, #9
1:  ldr     r1, [r5, #MCUS_NFCONTROL]
    tst     r1, r0
    beq     1b

    mov     pc, lr
END_FUNC nand_wait_ready

LOCAL_FUNC nand_read_page
/* Read a page from NAND and increment address pointer

Inputs:
    r0 : page number
    r4 : NAND_BASE
    r5 : MCUS_BASE
    r6 : address ptr
Outputs:
    r6 : address ptr
Clobbers:
    r2-r3
*/
    push    {r0-r1, lr}

    ldr     r3, [r5, #MCUS_NFCONTROL]

    movs    r1, #0
    strb    r1, [r4, #NAND_CMD]
    strb    r1, [r4, #NAND_ADDR]
    movs    r2, #BIT(4)
    tst     r3, r2
    beq     1f  // is small block?

    strb    r1, [r4, #NAND_ADDR]

1:  strb    r0, [r4, #NAND_ADDR]
    lsrs    r0, #8
    strb    r0, [r4, #NAND_ADDR]
    movs    r2, #BIT(3)
    tst     r3, r2
    beq     1f  // no extra row cycle?

    lsrs    r0, #8
    strb    r0, [r4, #NAND_ADDR]

1:  movs    r0, #1
    lsls    r0, #9
    movs    r2, #BIT(4)
    tst     r3, r2
    beq     1f  // is small block?

    lsls    r0, #4
    movs    r1, #0x30
    strb    r1, [r4, #NAND_CMD]

1:  bl      nand_wait_ready

1:  ldr     r1, [r4, #NAND_DATA]
    str     r1, [r6]
    adds    r6, #4
    subs    r0, #4
    bne     1b

    pop     {r0-r1, pc}
END_FUNC nand_read_page

FUNC early_crc32
/* CRC32 using 0xEDB88320 polynomial

Inputs:
    r0 : byte buffer
    r1 : buffer length
    r2 : initial crc32
Outputs:
    r0 : final value
Clobbers:
    r2-r3
*/
    push    {r4-r6, lr}
    mvns    r2, r2
    ldr     r4, =0xEDB88320
1:  cmp     r1, #0
    beq     4f
    ldrb    r5, [r0]
    adds    r0, #1
    eors    r2, r5
    movs    r6, #8
2:  lsrs    r2, #1
    bcc     3f
    eors    r2, r4
3:  subs    r6, #1
    bne     2b
    subs    r1, #1
    b       1b
4:  mvns    r0, r2
    pop     {r4-r6, pc}
END_FUNC early_crc32
