# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

project('fatfs', 'c',
        version : '0.16.2',
        default_options : [
            'c_std=c17'
        ],
)

inc = include_directories(
    '.',
)
dependencies = []
dependencies += dependency('picolibc', fallback : ['picolibc', 'picolibc_dep'])
dependencies += dependency('libpollux', fallback : ['libpollux', 'libpollux_dep'])
dependencies += dependency('libkernel_api', fallback : ['libkernel_api', 'libkernel_api_dep'])

fatfs = static_library('fatfs',
    'ff.c',
    'ffsystem.c',
    'ffunicode.c',

    include_directories : inc,
    dependencies : dependencies,
    install : false,
)

fatfs_dep = declare_dependency(
    include_directories : inc,
    link_with : [fatfs],
)
