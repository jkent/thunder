#!/bin/sh
# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

set -e

platform="$1"
project="$2"

toolchain="$project/toolchain.txt"
if [ ! -f "$toolchain" ]; then
    echo "Project '$project' not found" 1>&2
    exit 1
fi

builddir="buildDir.$platform.$project"
if [ ! -d "$builddir" ]; then
    meson setup -Dplatform="$platform" --cross-file="$toolchain" "$builddir"
fi

ninja -C "$builddir"
