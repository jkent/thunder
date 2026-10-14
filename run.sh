# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

#!/bin/sh

if [ -z "$1" ]; then
    echo "Usage: $0 [PROJECT]"
    exit 1
fi

builddir="buildDir.$1"
binary="$builddir/subprojects/$1/$1.bin"
if [ ! -f "$binary" ]; then
    echo "Project binary does not exist!" >&2
    exit 1
fi

if [ ! -d venv ]; then
    python -m venv venv
fi
. ./venv/bin/activate

if lsusb -d 0403:7BAD > /dev/null; then
    pip install libusb1
    #./udc_tool.py -l 0 "$binary" -x 0
    ./udc_tool.py "$binary"
else
    pip install pyserial
    ./uart_tool.py -b 1500000 -l 0x100000 "$binary" -x 0x100000 -t -w
fi
