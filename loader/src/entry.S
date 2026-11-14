/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include "arm.h"
#include "asm.S"
#include "lib/boot.h"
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

    /* switch to Thumb mode */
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
    str     r3, [r0, #ALIVE_GPIOSET]
    str     r3, [r0, #ALIVE_PWRGATE]

    /* detect NOR and jump into early.S */
    movs    r0, #0
    ldr     r2, [r0]
    str     r0, [r0]
    ldr     r1, [r0]
    str     r2, [r0]
    cmp     r0, r1
    beq     1f
    movs    r0, #BOOT_MODE_NOR
    bl      _early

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
    lsls    r1, r0, #14     /* 16 KiB */
    movs    r4, #0xAC
    lsls    r4, #24         /* NAND_BASE */
1:  cmp     r1, r6
    bls     2f
    bl      _nand_read_raw
    adds    r0, #1
    b       1b

2:  /* jump into early.S */
    movs    r0, #BOOT_MODE_NAND
    bl      _early

uart_boot:
    /* enable TX andf RX */
    ldr     r5, =GPIOA_BASE
    movs    r1, #1
    lsls    r1, #16         /* GPIOA8 ALTFN1 */
    str     r1, [r5, #GPIO_ALTFNL]
    ldr     r5, =UART0_BASE
    ldr     r1, =UART_UCON_TRANSMODE_INTPOLL | UART_UCON_RECVMODE_INTPOLL
    strh    r1, [r5, #UART_UCON]

uart_loop:
    bl      early_getc

1:  /* command to switch to 115200 baud */
    cmp     r0, #'-'
    bne     1f
    ldr     r0, =0x272
    str     r0, [r5, #UART_CLKGEN]
    movs    r0, #1
    strh    r0, [r5, #UART_BRD]
    b       uart_loop

1:  /* command to switch to 1.5 megabaud */
    cmp     r0, #'+'
    bne     1f
    movs    r0, #0x70
    str     r0, [r5, #UART_CLKGEN]
    movs    r0, #1
    strh    r0, [r5, #UART_BRD]
    b       uart_loop

1:  /* memory commands */
    cmp     r0, #'m'
    bne     1f

    bl      early_getc

2:  /* command to load memory */
    cmp     r0, #'l'
    bne     9f
    bl      early_get16le
    adds    r1, r0, #1
    movs    r0, r6
    bl      early_read
    movs    r2, #0
    bl      early_crc32
    bl      early_put32le
    adds    r6, r1
    b       uart_loop

1:  /* command to exit loop and run */
    cmp     r0, #'r'
    bne     1f

    /* jump into early.S */
    movs    r0, #BOOT_MODE_UART
    bl      _early

1:  /* default resposne */
9:  movs    r0, #'U'
    bl      early_putc
    b       uart_loop
END_FUNC _start

LOCAL_FUNC _nand_wait_ready
/* Wait until NAND is ready

Inputs:
    r5 : MCUS_BASE
Outputs:
    None
Clobbers:
    None
*/
    push    {r0-r1, lr}

    /* delay loop */
    movs    r0, #100
1:  subs    r0, #1
    bne     1b

    /* wait for ready */
    movs    r1, #1
    lsls    r1, #9          /* MCUS_NFCONTROL_RNB */
1:  ldr     r0, [r5, #MCUS_NFCONTROL]
    tst     r0, r1
    beq     1b              /* busy? */

    pop     {r0-r1, pc}
END_FUNC _nand_wait_ready

LOCAL_FUNC _nand_read_raw
/* Read a page from NAND and increment address pointer

Inputs:
    r0 : page number
    r4 : NAND_BASE
    r5 : MCUS_BASE
    r6 : address ptr
Outputs:
    r6 : address ptr
Clobbers:
    None
*/
    push    {r0-r3, lr}

    ldr     r3, [r5, #MCUS_NFCONTROL]

    movs    r1, #0
    strb    r1, [r4, #NAND_CMD]
    strb    r1, [r4, #NAND_ADDR]    /* col 1 */
    movs    r2, #BIT(4)
    tst     r3, r2
    beq     1f              /* is small block? */

    strb    r1, [r4, #NAND_ADDR]    /* col 2 */

1:  strb    r0, [r4, #NAND_ADDR]    /* row 1 */
    lsrs    r0, #8
    strb    r0, [r4, #NAND_ADDR]    /* row 2 */
    movs    r2, #BIT(3)
    tst     r3, r2
    beq     1f              /* no extra row cycle? */

    lsrs    r0, #8
    strb    r0, [r4, #NAND_ADDR]    /* row 3 */

1:  movs    r0, #1
    lsls    r0, #9          /* 512 */
    movs    r2, #BIT(4)
    tst     r3, r2
    beq     1f              /* is small block? */

    lsls    r0, #2          /* 2048 */
    movs    r1, #0x30
    strb    r1, [r4, #NAND_CMD]

1:  bl      _nand_wait_ready

1:  ldr     r1, [r4, #NAND_DATA]
    str     r1, [r6]
    adds    r6, #4
    subs    r0, #4
    cmp     r0, #0
    bne     1b

    pop     {r0-r3, pc}
END_FUNC _nand_read_raw

FUNC early_getc
/* Blocking read character from UART

Inputs:
    None
Outputs:
    r0 : rx byte
Clobbers:
    None
*/
    push    {r1-r2, r5, lr}

    movs    r1, #UART_TRSTATUS_RXREADY
    ldr     r5, =UART0_BASE
1:  ldr     r2, [r5, #UART_TRSTATUS]
    tst     r1, r2
    beq     1b
    ldrb    r0, [r5, #UART_RHB]

    pop     {r1-r2, r5, pc}
END_FUNC early_getc

FUNC early_read
/* Blocking read bytes from UART

Inputs:
    r0 : buffer
    r1 : length
Outputs:
    None
Clobbers:
    None
*/
    push    {r0-r2, lr}

    movs    r2, r0
2:  bl      early_getc
    strb    r0, [r2]
    adds    r2, #1
    subs    r1, #1
    bne     2b

    pop     {r0-r2, pc}
END_FUNC early_read

FUNC early_get16le
/* Blocking read u16le from UART

Inputs:
    None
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
END_FUNC early_get16le

FUNC early_putc
/* Blocking write character to UART

Inputs:
    r0 : tx byte
Outputs:
    None
Clobbers:
    None
*/
    push    {r1-r2, r5, lr}

    ldr     r5, =UART0_BASE
    strb    r0, [r5, #UART_THB]
    movs    r1, #UART_TRSTATUS_TXDONE
1:  ldr     r2, [r5, #UART_TRSTATUS]
    tst     r1, r2
    beq     1b

    pop     {r1-r2, r5, pc}
END_FUNC early_putc

FUNC early_put32le
/* Blocking write u32le from UART

Inputs:
    r0 : value
Outputs:
    None
Clobbers:
    None
*/
    push    {r0, lr}

    bl      early_putc
    lsrs    r0, #8
    bl      early_putc
    lsrs    r0, #8
    bl      early_putc
    lsrs    r0, #8
    bl      early_putc

    pop     {r0, pc}
END_FUNC early_put32le

FUNC early_crc32
/* CRC32 using 0xEDB88320 polynomial

Inputs:
    r0 : byte buffer
    r1 : buffer length
    r2 : initial crc32
Outputs:
    r0 : final value
Clobbers:
    None
*/
    push    {r1-r6, lr}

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

    pop     {r1-r6, pc}
END_FUNC early_crc32
