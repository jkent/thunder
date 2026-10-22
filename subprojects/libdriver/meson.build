# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

project('libdriver', 'c',
    version : '0.0.0',
    default_options : [
        'c_std=c17'
    ],
)

inc = include_directories('include')
dependencies = []
dependencies += dependency('libmach')
build_deps = dependencies
build_deps += dependency('libarm')
build_deps += dependency('libkernel_api')
build_deps += dependency('libutil')
build_deps += dependency('picolibc')

libdriver = static_library('libdriver',
    'src'/'driver'/'clock.c',
    'src'/'driver'/'dma.c',
    'src'/'driver'/'dram.c',
    'src'/'driver'/'fb.c',
    'src'/'driver'/'gpio.c',
    'src'/'driver'/'irq.c',
    'src'/'driver'/'mmu.c',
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

    'src'/'lib'/'btn.c',
    'src'/'lib'/'con.c',
    'src'/'lib'/'menu.c',
    'src'/'lib'/'mmc.c',
    'src'/'lib'/'stdio.c',

    include_directories : inc,
    dependencies : build_deps,
    install : false,
)

libdriver_dep = declare_dependency(
    dependencies : dependencies,
    include_directories : inc,
    link_with : [libdriver],
)
