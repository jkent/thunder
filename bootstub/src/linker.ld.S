/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

STACK_SIZE = 64K;

ENTRY(_start)

MEMORY
{
    ram (rwx) : ORIGIN = 0, LENGTH = 4M
}

PHDRS {
    text PT_LOAD;
    data PT_LOAD;
}

SECTIONS
{
    .entry : {
        __binary_start = .;
        __init_start = .;
        KEEP(*_entry.S.o(.text .text.* .rodata .rodata.*))
        . = ALIGN(512);
        __init_end = .;
    } >ram AT>ram :text

    .text : {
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

    .reloc : {
        *(.rel.dyn)
    } >ram AT>ram :text

    __rel_dyn_start = ADDR(.rel.dyn);
    __rel_dyn_end = __rel_dyn_start + SIZEOF(.rel.dyn);

    .got : {
        *(.got.plt)
        *(.got)
    } >ram AT>ram :text

    .data : {
        *(.data .data.*)
        *(.tdata .tdata.*)
        . = ORIGIN(ram) + 16K;
        __binary_end = .;
    } >ram AT>ram :data =0xFFFFFFFF

    .bss (NOLOAD) : {
        __bss_start = .;
        *(.bss .bss.*)
        *(COMMON)
        *(.tbss .tbss.*)
        *(.tcommon)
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

    /DISCARD/ (NOLOAD) :  {
        *(.dynamic)
    }

    __arm32_tls_tcb_offset = 0;
}

ASSERT(__init_end - __init_start <= 512, "init overflowed");
ASSERT(__binary_end - __binary_start <= 16384, "bianry overflowed");
