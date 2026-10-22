/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

STACK_SIZE = 128K;

ENTRY(_start)

MEMORY
{
    ram (rwx) : ORIGIN = 31M, LENGTH = 1M
}

PHDRS {
    text PT_LOAD;
    data PT_LOAD;
    tls PT_TLS;
}

SECTIONS
{
    . = ORIGIN(ram);

    .text : {
        __binary_start = .;
        __init_start = .;
        KEEP(*_entry.S.o(.text .text.* .rodata .rodata.*))
        KEEP(*_early.c.o(.text .text.* .rodata .rodata.*))
        . = ALIGN(512);
        __init_end = .;
        *(.text .text.*)
    } >ram AT>ram :text

    .rodata : {
        *(.rodata .rodata.*)
        . = ALIGN(4);
        __init_array_start = .;
        KEEP (*(SORT_BY_INIT_PRIORITY(.init_array.*) SORT_BY_INIT_PRIORITY(.ctors.*)))
        KEEP (*(.init_array .ctors))
        __init_array_end = .;
    } >ram AT>ram :text

    .data : {
        *(.data .data.*)
    } >ram AT>ram :data

    .tdata : {
        __tls_first = .;
        __tdata_start = .;
        __tdata_source = .;
        *(.tdata .tdata.*)
        . = ALIGN(8);
        __tdata_end = .;
        __binary_end = .;
    } >ram AT>ram :data :tls

    .tbss (NOLOAD) : {
        . = ALIGN(8);
        __bss_start = .;
        __tbss_start = .;
        *(.tbss .tbss.*)
        *(.tcommon)
        . = ALIGN(8);
        __tbss_end = .;
    } >ram AT>ram :data :tls

    .bss (NOLOAD) : {
        *(.bss .bss.*)
        *(COMMON)
        . = ALIGN(8);
        __bss_end = .;
    } >ram AT>ram :data

    .stack (NOLOAD) : {
        . = ALIGN(8);
        . += STACK_SIZE;
        __stack = .;
    } >ram AT>ram :data

    .heap (NOLOAD) : {
        __heap_start = .;
        . = ORIGIN(ram) + LENGTH(ram) - 64K;
        __heap_end = .;
    } >ram AT>ram :data

    .vectors (NOLOAD) : {
        __vectors_start = .;
        . += 64K;
        __vectors_end = .;
    } >ram AT>ram :data

    __arm32_tls_tcb_offset = 0;
}

ASSERT(__init_end - __init_start <= 512, "init overflowed");
