# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

project('pollux', 'c',
    version : '0.0.0',
    meson_version: '>= 1.1.0',
    default_options : [
        'c_std=c17'
    ],
)

dependencies = []
dependencies += dependency('picolibc')
dependencies += dependency('utils')
inc = include_directories('include')

pollux = static_library('pollux',
    sources : [
        'src'/'driver'/'clock.c',
        'src'/'driver'/'systick.c',
        'src'/'exception.c',
        'src'/'irq.c',
        'src'/'mmu.c',
    ],

    include_directories : inc,
    dependencies : dependencies,
    install : false,
)

pollux_arm = static_library('pollux_arm',
    sources : [
        'src'/'arm.c',
        'src'/'cache.S',
        'src'/'exception.S',
    ],
    c_args : ['-marm'],
    include_directories : inc,
    dependencies : dependencies,
    install : false,
)

pollux_dep = declare_dependency(
    include_directories : inc,
    dependencies : dependencies,
    link_with : [pollux, pollux_arm],
)
