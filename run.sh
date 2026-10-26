#!/bin/sh
# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

project="$1"

if [ -z "$project" ]; then
    echo "Usage: $0 [PROJECT]"
    exit 1
fi

builddir="buildDir.$project"
binary="$builddir/$project/$project.bin"
if [ ! -f "$binary" ]; then
    ./build.sh "$project" || echo "Project does not exist!" >&2 && exit 1
fi

if [ ! -d venv ]; then
    python -m venv venv
fi
. ./venv/bin/activate

if lsusb -d 0403:7BAD > /dev/null; then
    pip install asyncclick libusb1
    ./thunder.py mem load "$binary"
    ./thunder.py run
else
    pip install pyserial
    ./loader.py -P "$project" -b -w -f
fi
