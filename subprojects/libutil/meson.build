# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

project('libutil', 'c',
    version : '0.0.0',
    default_options : [
        'c_std=c17'
    ],
)

inc = include_directories('include')
build_deps = []
build_deps += dependency('libmach')
build_deps += dependency('picolibc')

libutil = static_library('libutil',
    'src'/'arm'/'exception.c',
    'src'/'arm'/'irq.c',
    'src'/'arm'/'mmu.c',

    'src'/'lib'/'atags.c',
    'src'/'lib'/'bch.c',
    'src'/'lib'/'crc32.c',
    'src'/'lib'/'debug.c',
    'src'/'lib'/'secded.c',

    include_directories : inc,
    dependencies : build_deps,
    install : false,
)

libutil_arm = static_library('libutil_arm',
    'src'/'arm'/'cache.S',
    'src'/'arm'/'exception.S',
    'src'/'arm'/'helpers.arm.c',

    c_args : ['-marm'],
    include_directories : inc,
    dependencies : build_deps,
    install : false,
)

libutil_dep = declare_dependency(
    include_directories : inc,
    link_with : [libutil, libutil_arm],
)
