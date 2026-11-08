# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

project('mach', 'c',
    version : '0.0.0',
    default_options : [
        'c_std=c17'
    ],
)

sources = files(
    'src'/'driver'/'clock.c',
    'src'/'driver'/'dma.c',
    'src'/'driver'/'dram.c',
    'src'/'driver'/'gpio.c',
    'src'/'driver'/'nand.c',
    'src'/'driver'/'nor.c',
    'src'/'driver'/'power.c',
    'src'/'driver'/'sdi.c',
    'src'/'driver'/'spi.c',
    'src'/'driver'/'systick.c',
    'src'/'driver'/'timer.c',
    'src'/'driver'/'uart.c',
    'src'/'lib'/'btn.c',
    'src'/'lib'/'mmc.c',
    'src'/'lib'/'stdio.c',
)

use_freertos = get_option('use_freertos')

compile_args = []
dependencies = []
dependencies += dependency('arm')
if use_freertos
    compile_args += [
        '-DUSE_FREERTOS=1',
    ]
    add_project_arguments('-DUSE_FREERTOS=1', language: 'c')
    dependencies += dependency('freertos')
    sources += files(
        'src'/'driver'/'uart_fifo.c',
        'src'/'driver'/'udc.c',
    )
endif
dependencies += dependency('pollux')
dependencies += dependency('utils')
dependencies += dependency('picolibc')
inc = include_directories('include')

mach = static_library('mach',
    sources,
    include_directories : inc,
    dependencies : dependencies,
    install : false,
)

mach_dep = declare_dependency(
    dependencies : dependencies,
    compile_args : compile_args,
    include_directories : inc,
    link_with : [mach],
)
