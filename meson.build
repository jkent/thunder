# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

project('thunder', 'c',
    version : '0.0.0',
)

subproject('picolibc', default_options: [
    'multilib=false',
    'picocrt=false',
])

subproject(meson.get_external_property('project'))
