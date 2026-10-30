# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

from sys import stderr
from time import time

class Progress:
    def __init__(self, total, width=80, draw=None):
        self._max = total or 1
        self._value = 0
        self._start = time()
        self._width = width
        if draw is not None:
            self._draw = draw
            self._update()

    def __enter__(self):
        return self

    def __exit__(self, exc_type, exc_val, exc_tb):
        if exc_type is None:
            self._value = self._max
            self._update()
        if self._value > 0:
            self._draw('')
        return False

    @staticmethod
    def _draw(text):
        if text == '':
            print(file=stderr)
        else:
            print(f'\r{text}', end='', file=stderr, flush=True)

    def _format(self, percent, total, remaining):
        width = max(self._width - 18, 0) + 1
        div = 100 / width
        bar = '▒' * int(percent // div) + '░' * (width - int(percent // div) - 1)
        total_str = f'{total//60:02d}:{total%60:02d}'
        remaining_str = f'{remaining//60:02d}:{remaining%60:02d}'
        return f'{bar} {percent:3d}% {remaining_str}/{total_str}'

    def _update(self):
        percent = int((self._value / self._max) * 100)
        elapsed = time() - self._start
        total = int((elapsed / self._value) * self._max) if self._value else 0
        remaining = int((elapsed / self._value) * (self._max - self._value)) if self._value else 0
        self._draw(self._format(percent, total, remaining))

    def remaining(self):
        return self._max - self._value

    def add(self, increment):
        self._value += increment
        self._update()
