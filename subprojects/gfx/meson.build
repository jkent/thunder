# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

project('gfx', 'c',
    version : '0.0.0',
    meson_version: '>= 1.1.0',
    default_options : [
        'c_std=c17'
    ],
)

inc = include_directories('include')
dependencies = []
dependencies += dependency('machine')
dependencies += dependency('pollux')
dependencies += dependency('picolibc')
dependencies += dependency('utils')

dp_type = get_option('platform')

gfx = static_library('gfx',
    sources : [
        'src'/'gfx'/'dp_' + dp_type + '.c',
        'src'/'gfx'/'fb.c',
        'src'/'gfx'/'font8x16.c',
        'src'/'gfx'/'con.c',
        'src'/'gfx'/'menu.c',
    ],
    include_directories : inc,
    dependencies : dependencies,
    install : false,
)

gfx_dep = declare_dependency(
    dependencies : dependencies,
    include_directories : inc,
    link_with : [gfx],
)
