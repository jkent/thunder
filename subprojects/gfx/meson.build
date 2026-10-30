# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

project('gfx', 'c',
    version : '0.0.0',
    default_options : [
        'c_std=c17'
    ],
)

inc = include_directories('include')
dependencies = []
dependencies += dependency('mach_api')
build_deps = dependencies
build_deps += dependency('mach')
build_deps += dependency('picolibc')
build_deps += dependency('utils')

gfx = static_library('gfx',
    'src'/'gfx'/'dp_didj.c',
    'src'/'gfx'/'dp_nc600.c',
    'src'/'gfx'/'fb.c',
    'src'/'gfx'/'con.c',
    'src'/'gfx'/'menu.c',

    include_directories : inc,
    dependencies : build_deps,
    install : false,
)

gfx_dep = declare_dependency(
    dependencies : dependencies,
    include_directories : inc,
    link_with : [gfx],
)
