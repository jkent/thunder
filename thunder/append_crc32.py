#!/usr/bin/env python3
# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

from zlib import crc32
from sys import argv
from pathlib import Path


crc = 0
with Path(argv[1]).open('rb') as fi:
    with Path(argv[2]).open('wb') as fo:
        while chunk := fi.read(4096):
            fo.write(chunk)
            crc = crc32(chunk, crc)
        fo.write(crc.to_bytes(4, 'little'))
