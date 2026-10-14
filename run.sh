# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

#!/bin/sh

if [ -z "$1" ]; then
    app=thunder
else
    app=$1
fi

if [ ! -d buildDir ]; then
    meson setup --cross-file=arm-none-eabi.txt buildDir || exit 1
else
    meson setup --reconfigure --cross-file=arm-none-eabi.txt buildDir || exit 1
fi
ninja -C buildDir

if [ ! -e buildDir/subprojects/$app/$app.bin ]; then
    echo "No such project to boot!" >&2
    exit 1
fi

if [ ! -d venv ]; then
    python -m venv venv
fi
. ./venv/bin/activate

if lsusb -d 0403:7BAD > /dev/null; then
    pip install libusb1
    #./udc_tool.py -l 0 buildDir/subprojects/$app/$app.bin -x 0
    ./udc_tool.py buildDir/subprojects/$app/$app.bin
else
    pip install pyserial
    ./uart_tool.py -b 1500000 -l 0 buildDir/subprojects/$app/$app.bin -x 0 -t -w
fi
