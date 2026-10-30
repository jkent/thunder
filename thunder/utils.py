# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

import os
import re

def hexdump(f, address=0, length=None):
    lines = []
    if length is None:
        length = os.fstat(f.fileno()).st_size
    offset = 0
    while offset < length:
        line = f'{address + offset:08x} | '
        chunk = f.read(16)
        for i in range(16):
            if offset + i < length:
                line += f'{chunk[i]:02x} '
            else:
                line += '   '
            if i % 4 == 3 and i < 15:
                line += ' '
        line += '| '
        for i in range(16):
            if offset + i < length:
                if 32 <= chunk[i] <= 126:
                    line += chr(chunk[i])
                else:
                    line += '.'
        lines.append(line)
        offset += len(chunk)
    return '\n'.join(lines)

def format_size(size):
    for unit in ['bytes', 'KiB', 'MiB']:
        if abs(size) < 1024:
            return f'{size} {unit}'
        size //= 1024
    return f'{size} GiB'

def scan_size(s):
    try:
        return int(s, 0)
    except ValueError:
        m = re.match(r'^(\d+) *(b|k|kb|kib|m|mb|mib|g|gb|gib)$', s, re.IGNORECASE)
        if not m:
            return None
        value = int(m.group(1))
        unit = m.group(2).lower()
        if unit in ['k', 'kib']:
            return value << 10
        elif unit == 'kb':
            return value * 10**3
        elif unit in ['m', 'mib']:
            return value << 20
        elif unit == 'mb':
            return value * 10**6
        elif unit in ['g', 'gib']:
            return value << 30
        elif unit == 'gb':
            return value * 10**9
        return value
