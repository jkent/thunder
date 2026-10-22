# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

project('libkernel_api', 'c',
        version : '0.0.0',
        default_options : [
            'c_std=c17'
        ],
)

inc = include_directories('include')

dependencies = []
dependencies += dependency('libutil')

libkernel_api_dep = declare_dependency(
    include_directories : inc,
    dependencies : dependencies,
)
