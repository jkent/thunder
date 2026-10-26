#!/usr/bin/env python3
# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

from zlib import crc32
from os import fstat
from sys import argv
from pathlib import Path


with Path(argv[1]).open('rb') as fi:
    length = fstat(fi.fileno()).st_size
    with Path(argv[2]).open('wb') as fo:
        # skip branch instruction
        fo.write(fi.read(4))
        # write length
        fi.read(4)
        fo.write(length.to_bytes(4, 'little'))
        while chunk := fi.read(4096):
            fo.write(chunk)

crc = 0
with Path(argv[2]).open('rb+') as f:
    while chunk := f.read(4096):
        crc = crc32(chunk, crc)
    f.write(crc.to_bytes(4, 'little'))
