# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

project('uart_tool', 'c',
    version : '0.0.1-preview3',
    default_options : [
        'c_std=c17'
    ],
)



cc = meson.get_compiler('c')
objcopy = find_program('objcopy')
objdump = find_program('objdump')

dependencies = []
dependencies += dependency('picolibc', fallback : ['picolibc', 'picolibc_dep'])
dependencies += dependency('libpollux', fallback : ['libpollux', 'libpollux_dep'])
dependencies += dependency('libkernel_api', fallback : ['libkernel_api', 'libkernel_api_dep'])
dependencies += dependency('libkernel', fallback : ['libkernel', 'libkernel_dep'])

linker_script = custom_target('linker_script',
    input : 'src/linker.ld.S',
    output : 'linker.ld',
    command : [cc.cmd_array(), '-E', '-P', '-x', 'c', '@INPUT@', '-o', '@OUTPUT@']
)

elf = executable(meson.project_name()+'.elf',
    sources : [
        'src'/'entry.S',
        'src'/'early.c',
        'src'/'exception.c',
        'src'/'exception.S',
        'src'/'init.c',
        'src'/'atags.c',
        'src'/'main.c',
        'src'/'comm.c',
    ],
    c_args : ['-mthumb'],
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

