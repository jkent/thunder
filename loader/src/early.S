/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include "arm.h"
#include "asm.S"
#include "lib/boot.h"
#include "mach/gpio.h"
#include "mach/uart.h"


    .syntax unified

DATA boot_info section=.bss align=4
    .word   0   /* memory_base */
    .word   0   /* memory_size */
    .word   0   /* working_base */
    .word   0   /* working_size */
    .byte   0   /* boot_mode */
END_DATA boot_info

    .text
    .thumb

FUNC _early
    movs    r4, r0
    movs    r6, #0
    cmp     r4, #BOOT_MODE_NOR
    bne     1f

    movs    r6, #1
    lsls    r6, #31

1:  bl      _relocate
    bl      icache_enable
    bl      _clear_bss

    ldr     r0, =boot_info
    str     r6, [r0, #0x00]
    str     r7, [r0, #0x04]
    strb    r4, [r0, #0x10]

    movs    r2, #WORKING_SIZE
    lsls    r2, #20
    adds    r1, r6, r7
    subs    r1, r2

    str     r1, [r0, #0x08]
    str     r2, [r0, #0x0C]

    bl      init
    movs    r0, #0
    movs    r1, #0
    bl      main
    b       .
END_FUNC _early

FUNC early_write
/* Blocking write bytes to UART

Inputs:
    r0 : buffer
    r1 : length
Outputs:
    None
Clobbers:
    r0-r2
*/
    push    {lr}
    movs    r2, r0
1:  ldrb    r0, [r2]
    bl      early_putc
    adds    r2, #1
    subs    r1, #1
    bne     1b
    pop     {pc}
END_FUNC early_write

FUNC early_puts
/* Print a character string

Inputs:
    r0 : null terminated string
Outputs:
    None
Clobbers:
    None
*/
    push    {r0-r1, lr}

    movs    r1, r0
1:  ldrb    r0, [r1]
    cmp     r0, #0
    beq     2f
    bl      early_putc
    adds    r1, #1
    b       1b

2:  pop     {r0-r1, pc}
END_FUNC early_puts

FUNC early_get32le
/* Blocking read u32le from UART

Inputs:
    None
Outputs:
    r0 : value
Clobbers:
    r1
*/
    push    {lr}
    bl      early_get16le
    movs    r1, r0
    bl      early_get16le
    lsls    r0, #16
    orrs    r0, r1
    pop     {pc}
END_FUNC early_get32le

LOCAL_FUNC _relocate
/* Relocates, applies fixups, and returns to the the relocation with stack adjusted

Inputs:
    r6 : memory base
    r7 : memory size
Outputs:
    r5 : memory base + memory size - 4 MiB
Clobbers:
    r0-r3
*/
    push    {r4}

    movs    r5, r6
    adds    r5, r7
    movs    r0, #WORKING_SIZE
    lsls    r0, #20         /* 8 MiB */
    subs    r5, r0

    movs    r0, #0          /* origin */
    movs    r1, #1
    lsls    r1, #14         /* length: 16 KiB */
    movs    r2, r5

1:  ldmia   r0!, {r3-r4}
    stmia   r2!, {r3-r4}
    cmp     r0, r1
    blo     1b

    adr     r0, 1f
    adds    r0, r5
1:  adds    r0, #5
    bx      r0

    ldr     r0, =__rel_dyn_start
    adds    r0, r5
    ldr     r1, =__rel_dyn_end
    adds    r1, r5
2:  cmp     r0, r1
    bhs     3f
    ldr     r2, [r0, #0]    /* r_offset */
    ldrb    r3, [r0, #4]    /* r_info */
    adds    r0, #8
    cmp     r3, #0x17       /* R_ARM_REALITIVE */
    bne     2b

    /* *(r_offset + delta) += delta */
    adds    r2, r5
    ldr     r3, [r2]
    adds    r3, r5
    str     r3, [r2]
    b       2b

3:  pop     {r4}

    add     sp, r5
    add     lr, r5
    mov     pc, lr
END_FUNC _relocate

LOCAL_FUNC _clear_bss
/* Initializes the .bss section, requires 8-byte alignment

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

2:  mov     pc, lr
END_FUNC _clear_bss
