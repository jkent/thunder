# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

project('libpollux', 'c',
    version : '0.0.0',
    default_options : [
        'c_std=c17'
    ],
)

inc = include_directories('include')
dependencies = []
dependencies += dependency('picolibc', fallback : ['picolibc', 'picolibc_dep'])
dependencies += dependency('libkernel_api', fallback : ['libkernel_api', 'libkernel_api_dep'])

libpollux = static_library('pollux',
    'src'/'arm'/'exception.c',
    'src'/'arm'/'mmu.c',

    'src'/'driver'/'clock.c',
    'src'/'driver'/'dma.c',
    'src'/'driver'/'dram.c',
    'src'/'driver'/'fb.c',
    'src'/'driver'/'gpio.c',
    'src'/'driver'/'irq.c',
    'src'/'driver'/'nand.c',
    'src'/'driver'/'nor.c',
    'src'/'driver'/'power.c',
    'src'/'driver'/'sdi.c',
    'src'/'driver'/'spi.c',
    'src'/'driver'/'systimer.c',
    'src'/'driver'/'timer.c',
    'src'/'driver'/'uart.c',
    'src'/'driver'/'uart_fifo.c',
    'src'/'driver'/'udc.c',

    'src'/'lib'/'atags.c',
    'src'/'lib'/'bch.c',
    'src'/'lib'/'btn.c',
    'src'/'lib'/'con.c',
    'src'/'lib'/'crc32.c',
    'src'/'lib'/'debug.c',
    'src'/'lib'/'menu.c',
    'src'/'lib'/'mmc.c',
    'src'/'lib'/'secded.c',
    'src'/'lib'/'stdio.c',

    include_directories : inc,
    dependencies : dependencies,
    install : false,
)

libpollux_arm = static_library('pollux_arm',
    'src'/'arm'/'cache.S',
    'src'/'arm'/'exception.S',
    'src'/'arm'/'helpers.arm.c',

    c_args : ['-marm'],
    include_directories : inc,
    dependencies : dependencies,
    install : false,
)

libpollux_dep = declare_dependency(
    include_directories : inc,
    link_with : [libpollux, libpollux_arm],
)
