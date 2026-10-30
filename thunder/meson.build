# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

cc = meson.get_compiler('c')
objcopy = find_program('objcopy')
objdump = find_program('objdump')

add_global_arguments('-DUSE_DMA=1', language: 'c')
add_global_arguments('-DUSE_KERNEL=1', language: 'c')

subproject('picolibc', default_options: [
    'multilib=false',
    'picocrt=false',
])

inc = include_directories('include')
build_deps = []
build_deps += dependency('gfx')
build_deps += dependency('kernel')
build_deps += dependency('mach')
build_deps += dependency('picolibc')
build_deps += dependency('utils')

linker_script = custom_target('linker_script',
    input : 'src/linker.ld.S',
    output : 'linker.ld',
    command : [cc.cmd_array(), '-D__LINKER__', '-E', '-P', '-x', 'c', '@INPUT@', '-o', '@OUTPUT@']
)

elf = executable(meson.project_name()+'.elf',
    sources : [
        'src'/'entry.S',
        'src'/'init.c',
        'src'/'main.c',
        'src'/'didj'/'buttons.c',
        'src'/'thunder_gadget.c',
        'src'/'thunder_requests.c',
        'src'/'menu_task.c',
    ],
    dependencies : build_deps,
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
