# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

project(meson.get_external_property('project'), 'c',
    version : meson.get_external_property('version'),
    meson_version: '>= 1.1.0',
)

platform = get_option('platform')

if platform == 'didj'
    add_global_arguments('-DPLATFORM_DIDJ=1', language : 'c')
elif platform == 'nc600'
    add_global_arguments('-DPLATFORM_NC600=1', language : 'c')
endif

subdir(meson.get_external_property('project'))
