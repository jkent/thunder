# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

project('tinyusb', 'c',
    version: run_command('git', '-C', 'tinyusb', 'describe', '--tags', '--always', '--dirty', check: false).stdout().strip(),
    meson_version: '>= 1.1.0',
    default_options : [
        'c_std=c17',
    ],
)

inc = include_directories([
    '.',
    'tinyusb'/'src',
])

dependencies = []
dependencies += dependency('arm')
dependencies += dependency('freertos')
dependencies += dependency('pollux')
dependencies += dependency('picolibc')

tinyusb = static_library('tinyusb',
    sources : [
        'tinyusb'/'src'/'tusb.c',
        'tinyusb'/'src'/'common'/'tusb_fifo.c',
        'tinyusb'/'src'/'device'/'usbd.c',
        #'tinyusb'/'src'/'typec'/'usbc.c',
        #'tinyusb'/'src'/'class'/'audio'/'audio_device.c',
        #'tinyusb'/'src'/'class'/'cdc'/'cdc_device.c',
        #'tinyusb'/'src'/'class'/'dfu'/'dfu_device.c',
        #'tinyusb'/'src'/'class'/'dfu'/'dfu_rt_device.c',
        #'tinyusb'/'src'/'class'/'hid'/'hid_device.c',
        #'tinyusb'/'src'/'class'/'midi'/'midi_device.c',
        #'tinyusb'/'src'/'class'/'midi'/'midi2_device.c',
        #'tinyusb'/'src'/'class'/'msc'/'msc_device.c',
        #'tinyusb'/'src'/'class'/'mtp'/'mtp_device.c',
        #'tinyusb'/'src'/'class'/'net'/'ecm_rndis_device.c',
        #'tinyusb'/'src'/'class'/'net'/'ncm_device.c',
        #'tinyusb'/'src'/'class'/'printer'/'printer_device.c',
        #'tinyusb'/'src'/'class'/'usbtmc'/'usbtmc_device.c',
        #'tinyusb'/'src'/'class'/'video'/'video_device.c',
        'tinyusb'/'src'/'class'/'vendor'/'vendor_device.c',
        #'tinyusb'/'src'/'class'/'audio'/'audio_host.c',
        #'tinyusb'/'src'/'host'/'usbh.c',
        #'tinyusb'/'src'/'host'/'hub.c',
        #'tinyusb'/'src'/'class'/'cdc'/'cdc_host.c',
        #'tinyusb'/'src'/'class'/'hid'/'hid_host.c',
        #'tinyusb'/'src'/'class'/'midi'/'midi_host.c',
        #'tinyusb'/'src'/'class'/'midi'/'midi2_host.c',
        #'tinyusb'/'src'/'class'/'msc'/'msc_host.c',
    ],
    include_directories : inc,
    dependencies : dependencies,
    install : false,
)

tinyusb_dep = declare_dependency(
    dependencies : dependencies,
    include_directories : inc,
    link_with: [tinyusb],
)
