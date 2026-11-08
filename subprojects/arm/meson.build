# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

project('arm', 'c',
    version : '0.0.0',
    default_options : [
        'c_std=c17'
    ],
)

inc = include_directories('include')
dependencies = []
dependencies += dependency('pollux')
dependencies += dependency('picolibc')

arm = static_library('arm',
    'src'/'exception.c',
    'src'/'irq.c',
    'src'/'mmu.c',

    include_directories : inc,
    dependencies : dependencies,
    install : false,
)

arm_arm = static_library('arm_arm',
    'src'/'arm.c',
    'src'/'cache.S',
    'src'/'exception.S',

    c_args : ['-marm'],
    include_directories : inc,
    dependencies : dependencies,
    install : false,
)

arm_dep = declare_dependency(
    include_directories : inc,
    link_with : [arm, arm_arm],
)
