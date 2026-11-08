# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

project('utils', 'c',
    version : '0.0.0',
    default_options : [
        'c_std=c17'
    ],
)

inc = include_directories('include')
dependencies = []
dependencies += dependency('picolibc')

utils = static_library('utils',
    'src'/'atags.c',
    'src'/'bch.c',
    'src'/'crc32.c',
    'src'/'debug.c',
    'src'/'secded.c',

    include_directories : inc,
    dependencies : dependencies,
    install : false,
)

utils_dep = declare_dependency(
    include_directories : inc,
    link_with : [utils],
)
