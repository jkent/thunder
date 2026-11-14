# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

project('freertos', 'c',
    version: run_command('git', '-C', 'FreeRTOS-Kernel', 'describe', '--tags', '--always', '--dirty', check: false).stdout().strip(),
    meson_version: '>= 1.1.0',
    default_options : [
        'c_std=c17',
    ],
)

#add_project_arguments('-DTHUMB_INTERWORK=1', language: 'c')

inc = include_directories([
    '.',
    'FreeRTOS-Kernel'/'include',
])

dependencies = []
dependencies += dependency('picolibc')
dependencies += dependency('pollux')

freertos = static_library('freertos',
    sources : [
        'FreeRTOS-Kernel'/'croutine.c',
        'FreeRTOS-Kernel'/'event_groups.c',
        'FreeRTOS-Kernel'/'list.c',
        'FreeRTOS-Kernel'/'queue.c',
        'FreeRTOS-Kernel'/'stream_buffer.c',
        'FreeRTOS-Kernel'/'tasks.c',
        'FreeRTOS-Kernel'/'timers.c',
        'FreeRTOS-Kernel'/'portable'/'MemMang'/'heap_3.c',
    ],

    include_directories : inc,
    dependencies : dependencies,
    install : false,
)

freertos_arm = static_library('freertos_arm',
    sources : [
        'port.c',
        'portASM.S',
    ],
    c_args : ['-marm'],
    include_directories : inc,
    dependencies : dependencies,
    install : false,
)

freertos_dep = declare_dependency(
    dependencies : dependencies,
    include_directories : inc,
    link_with: [freertos, freertos_arm],
)
