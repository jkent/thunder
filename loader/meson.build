# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

cc = meson.get_compiler('c')
objcopy = find_program('objcopy')
objdump = find_program('objdump')

subproject('picolibc', default_options: [
    'format-default=m',
    'multilib=false',
    'picocrt=false',
    'thread-local-storage=false',
])

machine_options = []
if get_option('platform') == 'nc600'
    machine_options += [
        'use_hwecc=true',
    ]
endif
subproject('machine', default_options : machine_options)

dependencies = []
dependencies += dependency('gfx')
dependencies += dependency('machine')
dependencies += dependency('pollux')
dependencies += dependency('utils')
dependencies += dependency('picolibc')

linker_script = custom_target('linker_script',
    input : 'src/linker.ld.S',
    output : 'linker.ld',
    command : [cc.cmd_array(), '-D__LINKER__', '-I../subprojects/utils/include', '-E', '-P', '-x', 'c', '@INPUT@', '-o', '@OUTPUT@']
)

elf = executable(meson.project_name()+'.elf',
    sources : [
        'src'/'entry.S',
        'src'/'early.S',
        'src'/'init.c',
        'src'/'main.c',
        'src'/'kernel_boot.c',
        'src'/'nand.c',
        'src'/'stdio.c',
        'src'/'tfs.c',
        'src'/'thunder_boot.c',
        'src'/'uart_boot.c',
    ],
    dependencies : dependencies,
    link_args : ['-T', linker_script.full_path(), '-Wl,-Map=' + meson.current_build_dir()/meson.project_name()+'.map'],
    link_depends : linker_script,
    install : false,
)

custom_target(meson.project_name()+'.bin',
    build_by_default : true,
    input : elf,
    output : meson.project_name()+'.bin',
    command : [objcopy, '-O', 'binary', '@INPUT@', '@OUTPUT@'],
)

custom_target(meson.project_name()+'.lst',
    build_by_default : true,
    input : elf,
    output : meson.project_name()+'.lst',
    command : [objdump, '-d', '-S', '-C', '@INPUT@'],
    capture : true,
)
