# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

project('libarm', 'c',
    version : '0.0.0',
    default_options : [
        'c_std=c17'
    ],
)

inc = include_directories('include')
build_deps = []
build_deps += dependency('libutil')
build_deps += dependency('picolibc')

libarm = static_library('libarm',
    'src'/'arm'/'exception.c',

    include_directories : inc,
    dependencies : build_deps,
    install : false,
)

libarm_arm = static_library('libarm_arm',
    'src'/'arm'/'cache.S',
    'src'/'arm'/'exception.S',
    'src'/'arm'/'helpers.arm.c',

    c_args : ['-marm'],
    include_directories : inc,
    dependencies : build_deps,
    install : false,
)

libarm_dep = declare_dependency(
    include_directories : inc,
    link_with : [libarm, libarm_arm],
)
