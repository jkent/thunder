# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

from sys import stderr
from time import time


class Progress:
    def __init__(self, total):
        self._max = total or 1
        self._value = 0
        self._start = time()

    def __enter__(self):
        return self

    def __exit__(self, exc_type, exc_val, exc_tb):
        if exc_type is None:
            self._value = self._max
            self._update()
        if self._value > 0:
            print(file=stderr)
        return False

    def _update(self):
        percent = int((self._value / self._max) * 100)
        bar = '#' * int(percent // 2) + '-' * (50 - int(percent // 2))
        elapsed = time() - self._start

        total = (elapsed / self._value) * self._max
        total_minutes = int(total // 60)
        total_seconds = int(total % 60)
        total_str = f'{total_minutes:02d}:{total_seconds:02d}'

        remaining = (elapsed / self._value) * (self._max - self._value)
        remaining_minutes = int(remaining // 60)
        remaining_seconds = int(remaining % 60)
        remaining_str = f'{remaining_minutes:02d}:{remaining_seconds:02d}'

        print(f'\r[{bar}] {percent: 3d}%  {remaining_str}/{total_str}', end='', file=stderr, flush=True)

    def add(self, increment):
        self._value += increment
        self._update()
