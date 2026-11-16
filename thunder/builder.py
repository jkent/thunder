# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

import shutil
import subprocess
from os import path
from pathlib import Path


class BuildError(RuntimeError):
    pass

ROOT_DIR = Path(path.dirname(__file__), '..').resolve()

class Builder:
    def __init__(self, project, platform='didj', printer=print):
        self.project = project
        self.platform = platform
        self.printer = printer
        self.builddir = Path(ROOT_DIR, f'buildDir.{platform}.{project}').resolve()
        self.toolchain = Path(ROOT_DIR, project, 'toolchain.txt').resolve()
        self.binary = Path(self.builddir, project, f'{project}.bin').resolve()

    def _meson(self, rebuild=False):
        if rebuild and self.builddir.exists():
            shutil.rmtree(self.builddir)

        if self.builddir.exists():
            command = ['meson', 'setup', f'-Dplatform={self.platform}', f'--cross-file={self.toolchain}', '--reconfigure', self.builddir]
        else:
            command = ['meson', 'setup', f'-Dplatform={self.platform}', f'--cross-file={self.toolchain}', self.builddir]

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

        if process.poll():
            raise BuildError("Error running meson")

    def _ninja(self):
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

        if process.poll():
            raise BuildError("Error running ninja")

    def build(self, rebuild=False):
        if not self.builddir.exists() or rebuild:
            self._meson(rebuild)
        self._ninja()
