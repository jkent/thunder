# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

import shutil
import subprocess
from os import path
from pathlib import Path


ROOT_DIR = Path(path.dirname(__file__), '..').resolve()

class Builder:
    def __init__(self, project, printer=print):
        self.printer = printer
        self.builddir = Path(ROOT_DIR, f'buildDir.{project}').resolve()
        self.toolchain = Path(ROOT_DIR, project, 'toolchain.txt').resolve()
        self.binary = Path(ROOT_DIR, f'buildDir.{project}', project, f'{project}.bin').resolve()

    def _meson(self, rebuild=False):
        if rebuild and self.builddir.exists():
            shutil.rmtree(self.builddir)

        if self.builddir.exists():
            command = ['meson', 'setup', f'--cross-file={self.toolchain}', '--reconfigure', self.builddir]
        else:
            command = ['meson', 'setup', f'--cross-file={self.toolchain}', self.builddir]

        process = subprocess.Popen(
            command, cwd=ROOT_DIR,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            bufsize=1,
        )

        while True:
            line = process.stdout.readline()
            if not line and process.poll() is not None:
                break
            if line:
                self.printer(line, end='')

        return process.poll()

    def build(self, rebuild=False):
        if not self.builddir.exists() or rebuild:
            rc = self._meson(rebuild)
            if rc != 0:
                return rc

        command = ['ninja', '-C', self.builddir]
        process = subprocess.Popen(
            command, cwd=ROOT_DIR,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            bufsize=1,
        )
        while True:
            line = process.stdout.readline()
            if not line and process.poll() is not None:
                break
            if line:
                self.printer(line, end='')
        return process.poll()
