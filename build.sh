# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

#!/bin/sh

if [ -z "$1" ]; then
    echo "Usage: $0 [PROJECT]"
    exit 1
fi

toolchain="subprojects/$1/toolchain.txt"
if [ ! -f "$toolchain" ]; then
    echo "Unknown project: $1" >&2
    exit 1
fi

builddir="buildDir.$1"
if [ ! -d "$builddir" ]; then
    meson setup --cross-file="$toolchain" "$builddir" || exit 1
else
    meson setup --cross-file="$toolchain" --reconfigure "$builddir" || exit 1
fi

ninja -C "$builddir" || exit 1
