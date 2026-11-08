#!/bin/sh
# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

set -e

project="$1"

toolchain="$project/toolchain.txt"
if [ ! -f "$toolchain" ]; then
    echo "Project '$project' not found" 1>&2
    exit 1
fi

builddir="buildDir.$project"
if [ ! -d "$builddir" ]; then
    meson setup --cross-file="$toolchain" "$builddir"
fi

ninja -C "$builddir"

