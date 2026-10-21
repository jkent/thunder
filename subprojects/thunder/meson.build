# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

project('thunder', 'c',
    version : '0.0.0',
)

cc = meson.get_compiler('c')
objcopy = find_program('objcopy')
objdump = find_program('objdump')

inc = include_directories('include')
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
        'src'/'init.c',
        'src'/'main.c',
        'src'/'didj'/'buttons.c',
        'src'/'didj'/'display.c',
        'src'/'didj'/'nand_chip.c',
        #'src'/'nc600'/'nand_chip.c',
        'src'/'thunder_gadget.c',
        'src'/'menu_task.c',
    ],
    dependencies : dependencies,
    include_directories : inc,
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
