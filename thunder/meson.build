# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

cc = meson.get_compiler('c')
objcopy = find_program('objcopy')
objdump = find_program('objdump')

subproject('picolibc', default_options: [
    'multilib=false',
    'picocrt=false',
])

machine_options = [
    'use_freertos=true',
]
if get_option('platform') == 'nc600'
    machine_options += [
        'use_hwecc=true',
    ]
endif
subproject('machine', default_options : machine_options)

inc = include_directories('include')
dependencies = []
dependencies += dependency('freertos')
dependencies += dependency('gfx')
dependencies += dependency('machine')
dependencies += dependency('picolibc')
dependencies += dependency('udc')
#dependencies += dependency('tinyusb')
dependencies += dependency('utils')

linker_script = custom_target('linker_script',
    input : 'src/linker.ld.S',
    output : 'linker.ld',
    command : [cc.cmd_array(), '-D__LINKER__', '-I../subprojects/utils/include', '-E', '-P', '-x', 'c', '@INPUT@', '-o', '@OUTPUT@']
)

elf = executable(meson.project_name()+'.elf',
    sources : [
        'src'/'boot.S',
        'src'/'init.c',
        'src'/'main.c',
        'src'/'didj'/'buttons.c',
        'src'/'menu_task.c',
    ],
    dependencies : dependencies,
    include_directories : inc,
    link_args : ['-T', linker_script.full_path(), '-Wl,-Map=' + meson.current_build_dir()/meson.project_name()+'.map'],
    link_depends : linker_script,
    install : false,
)

pre_bin = custom_target(meson.project_name()+'.pre.bin',
    build_by_default : true,
    input : elf,
    output : meson.project_name()+'.pre.bin',
    command : [objcopy, '-O', 'binary', '@INPUT@', '@OUTPUT@'],
)

custom_target(meson.project_name()+'.bin',
    build_by_default : true,
    input : pre_bin,
    output : meson.project_name()+'.bin',
    command : ['bintool.py', '@INPUT@', '@OUTPUT@'],
)

custom_target(meson.project_name()+'.lst',
    build_by_default : true,
    input : elf,
    output : meson.project_name()+'.lst',
    command : [objdump, '-d', '-S', '-C', '@INPUT@'],
    capture : true,
)
