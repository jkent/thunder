# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

from cmd2 import Color, stylize
from rich.style import Style
from sys import stderr
from time import time

class Progress:
    def __init__(self, total, width=80, draw=None, text=''):
        self._max = total or 1
        self._value = 0
        self._start = time()
        self._width = width
        self._text = text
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
    def _draw(bar):
        if bar == '':
            print(file=stderr)
        else:
            print(f'\r{bar}', end='', file=stderr, flush=True)

    def _format(self, percent, total, remaining):
        if self._text:
            width = max(self._width - 20, 0) + 1 - len(self._text) - 1
        else:
            width = max(self._width - 20, 0) + 1
        bar = '▒' * int(percent * width) + '░' * (width - int(percent * width) - 1)
        total_str = f'{total // 60:02d}:{total % 60:02d}'
        remaining_str = f'{remaining // 60:02d}:{remaining % 60:02d}'
        if self._text:
            text = stylize(self._text, Style(color=Color.YELLOW))
            return f'{text} [{bar}] {int(percent * 100):3d}% {remaining_str}/{total_str}'
        else:
            return f'[{bar}] {int(percent * 100):3d}% {remaining_str}/{total_str}'

    def _update(self):
        percent = self._value / self._max
        elapsed = time() - self._start
        total = int((elapsed / self._value) * self._max) if self._value else 0
        remaining = int((elapsed / self._value) * (self._max - self._value)) if self._value else 0
        self._draw(self._format(percent, total, remaining))

    def remaining(self):
        return self._max - self._value

    def add(self, increment):
        self._value += increment
        self._update()
