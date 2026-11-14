# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

project('fatfs', 'c',
    version : '0.16.2',
    meson_version: '>= 1.1.0',
    default_options : [
        'c_std=c17'
    ],
)

inc = include_directories(
    '.',
)
dependencies = []
dependencies += dependency('machine')
dependencies += dependency('kernel_api')
dependencies += dependency('picolibc')

fatfs = static_library('ff',
    sources : [
        'ff.c',
        'ffsystem.c',
        'ffunicode.c',
    ],
    include_directories : inc,
    dependencies : dependencies,
    install : false,
)

fatfs_dep = declare_dependency(
    include_directories : inc,
    link_with : [fatfs],
)
