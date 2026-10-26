# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

import shutil
import subprocess
from os import path
from pathlib import Path


ROOT_DIR = Path(path.dirname(__file__), '..').resolve()

class Builder:
    def __init__(self, project):
        self.builddir = Path(ROOT_DIR, f'buildDir.{project}').resolve()
        self.toolchain = Path(ROOT_DIR, project, 'toolchain.txt').resolve()
        self.binary = Path(ROOT_DIR, f'buildDir.{project}', project, f'{project}.bin').resolve()

    def _meson(self, rebuild=False):
        if rebuild and self.builddir.exists():
            shutil.rmtree(self.builddir)

        if self.builddir.exists():
            command = ['meson', 'setup', f'--cross-file="{self.toolchain}"', '--reconfigure', self.builddir]
        else:
            command = ['meson', 'setup', f'--cross-file={self.toolchain}"', self.builddir]

        result = subprocess.check_call(command, cwd=ROOT_DIR)
        if result:
            exit(result)

    def run(self, force=False):
        if not self.builddir.exists():
            self._meson()

        if not self.binary.exists() or force:
            command = ['ninja', '-C', self.builddir]
            result = subprocess.check_call(command, cwd=ROOT_DIR)
            if result:
                exit(result)
