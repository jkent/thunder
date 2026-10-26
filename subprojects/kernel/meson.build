# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

project('kernel', 'c',
        version : '0.0.0',
        default_options : [
            'c_std=c17'
        ],
)

inc = include_directories('include')

dependencies = []
dependencies += dependency('utils')
libkernel_api = declare_dependency(
    include_directories : inc,
    dependencies : dependencies,
)

dependencies = []
dependencies += dependency('kernel_api')
build_deps = dependencies
build_deps += dependency('mach')
build_deps += dependency('utils')
build_deps += dependency('picolibc')

kernel = static_library('kernel',
    'src'/'exception.c',
    'src'/'exception.S',
    'src'/'kcond.c',
    'src'/'kcrit.c',
    'src'/'kctx.S',
    'src'/'kmut.c',
    'src'/'kqueue.c',
    'src'/'ksem.c',
    'src'/'ktask.c',
    'src'/'ktimer.c',

    include_directories : inc,
    dependencies : build_deps,
    install : false,
)

kernel_dep = declare_dependency(
    dependencies : dependencies,
    include_directories : inc,
    link_with : [kernel],
)
