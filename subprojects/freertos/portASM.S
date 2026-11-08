#include "arm.h"
#include "asm.S"
#include "mach/timer.h"

    .syntax unified
    .eabi_attribute Tag_ABI_align_preserved, 1
    .text
    .arm

    /* Variables and functions. */
    .extern pxCurrentTCB
    .extern ulPortYieldRequired
    .extern vTaskSwitchContext

    .global vPortDisableInterrupts
    .global vPortEnableInterrupts
    .global vPortEnterCritical
    .global vPortExitCritical
    .global FreeRTOS_SWI_Handler
    .global FreeRTOS_IRQ_Handler
    .global FreeRTOS_Tick_Handler
    .global vPortRestoreTaskContext


.macro portSAVE_CONTEXT
    stmdb   sp!, {r0}

    /* Set R0 to point to the task stack pointer. */
    stmdb   sp, {sp}^
    nop
    sub     sp, #4
    ldmia   sp!, {r0}

    /* Push the return address onto the stack. */
    stmdb   r0!, {lr}

    /* Now we have saved LR we can use it instead of R0. */
    mov     lr, r0

    /* Pop R0 so we can save it onto the system mode stack. */
    ldmia   sp!, {r0}

    /* Push all the system mode registers onto the task stack. */
    stmdb   lr, {r0-lr}^
    nop
    sub     lr, #68

    /* Push the SPSR onto the task stack. */
    ldr     r0, =ulCriticalNesting
    ldr     r1, [r0]
    mrs     r2, spsr
    stmia   lr, {r1, r2}

    /* Store the new top of stack for the task. */
    ldr     r0, =pxCurrentTCB
    ldr     r0, [r0]
    str     lr, [r0]
.endm


.macro portRESTORE_CONTEXT
    ldr     r0, =pxCurrentTCB
    ldr     r0, [r0]
    ldr     lr, [r0]

    /* The critical nesting depth and SPSR are the first items on the stack. */
    ldr     r0, =ulCriticalNesting
    ldmia   lr!, {r1, r2}
    str     r1, [r0]
    msr     spsr_cxsf, r2

    /* Restore all system mode registers for the task. */
    ldmia   lr, {r0-r14}^
    nop

    /* Restore the return address. */
    ldr     lr, [lr, #+60]

    /* And return - correcting the offset in the LR to obtain the */
    /* correct address. */
    movs    pc, lr
.endm


FUNC vPortDisableInterrupts
    mrs     r0, cpsr
    orr     r0, #0xC0
    msr     cpsr, r0
    bx      lr
END_FUNC vPortDisableInterrupts


FUNC vPortEnableInterrupts
    mrs     r0, cpsr
    orr     r0, #0xC0
    msr     cpsr, r0
    bx      lr
END_FUNC vPortEnableInterrupts


FUNC vPortEnterCritical
    mrs     r0, cpsr
    orr     r0, #0xC0
    msr     cpsr, r0
    ldr     r0, =ulCriticalNesting
    ldr     r1, [r0]
    add     r1, #1
    str     r1, [r0]
    bx      lr
END_FUNC vPortEnterCritical


FUNC vPortExitCritical
    ldr     r0, =ulCriticalNesting
    ldr     r1, [r0]
    cmp     r1, #0
    ble     1f
    sub     r1, #1
    str     r1, [r0]
    cmp     r1, #0
    bne     1f
    mrs     r0, cpsr
    bic     r0, #0xC0
    msr     cpsr, r0
1:  bx      lr
END_FUNC vPortExitCritical


FUNC vPortISRStartFirstTask
    portRESTORE_CONTEXT
END_FUNC vPortISRStartFirstTask


FUNC FreeRTOS_SWI_Handler
    portSAVE_CONTEXT
    bl      vTaskSwitchContext
    portRESTORE_CONTEXT
END_FUNC FreeRTOS_SWI_Handler


FUNC FreeRTOS_IRQ_Handler
    sub     lr, #4
    stmdb   sp!, {r0-r3, r12, lr}
    blx     irq_dispatcher
    ldr     r0, =ulPortYieldRequired
    ldr     r1, [r0]
    cmp     r1, #0
    ldmiaeq sp!, {r0-r3, r12, pc}^
    mov     r1, #0
    str     r1, [r0]
    ldmia   sp!, {r0-r3, r12, lr}
    portSAVE_CONTEXT
    bl      vTaskSwitchContext
    portRESTORE_CONTEXT
END_FUNC FreeRTOS_IRQ_Handler


FUNC FreeRTOS_Tick_Handler
    push    {r0, lr}
    ldr     r0, =TIMER0_BASE
    ldr     r1, [r0, #TIMER_CONTROL]
    str     r1, [r0, #TIMER_CONTROL]
    bl      xTaskIncrementTick
    cmp     r0, #0
    beq     1f
    ldr     r0, =ulPortYieldRequired
    mov     r1, #1
    str     r1, [r0]
1:  pop     {r0, lr}
END_FUNC FreeRTOS_Tick_Handler
