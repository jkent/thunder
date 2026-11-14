# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

project('udc', 'c',
    version : '0.0.0',
    meson_version: '>= 1.1.0',
    default_options : [
        'c_std=c17'
    ],
)

dependencies = []
dependencies += dependency('freertos')
dependencies += dependency('machine')
dependencies += dependency('picolibc')
dependencies += dependency('pollux')
dependencies += dependency('utils')
inc = include_directories('include')

udc = static_library('udc',
    sources : [
        'src'/'gadget'/'thunder_gadget.c',
        'src'/'gadget'/'thunder_requests.c',
        'src'/'udc'/'udc.c',
    ],

    include_directories : inc,
    dependencies : dependencies,
    install : false,
)

udc_dep = declare_dependency(
    dependencies : dependencies,
    include_directories : inc,
    link_with : [udc],
)
