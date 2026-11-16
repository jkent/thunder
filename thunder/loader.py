# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

from cmd2 import Color, stylize
from io import BytesIO
from itertools import batched
from os import SEEK_END
from rich.style import Style
from sys import stderr
from time import sleep
from zlib import crc32

from .builder import Builder
from .progress import Progress


class CommunicationError(RuntimeError):
    pass

class PowerLossError(RuntimeError):
    pass

class Loader:
    def __init__(self, serial, platform='didj', fast=True, wait_power=True):
        self.serial = serial
        self.platform = platform
        self.serial.timeout = 1
        self._fast = fast
        self._wait_power = wait_power

    def bootstrap(self):
        builder = Builder('loader', self.platform)
        builder.build()

        while True:
            if self._wait_power and self.serial.cts:
                text = stylize('Waiting for device to power on... ', Style(color=Color.YELLOW))
                print(text, file=stderr, end='', flush=True)
                while self.serial.cts:
                    sleep(0.01)
                text = stylize('OK', Style(color=Color.GREEN))
                print(text, file=stderr)
                sleep(0.5)

            try:
                self.serial.baudrate = 19200
                self._reset()
                with open(builder.binary, 'rb') as f:
                    self._write(f.read(1), True)
                    response = self.serial.read()
                    if response == b'':
                        text = stylize('Trying tiny bootstrap... ', Style(color=Color.YELLOW))
                        print(text, file=stderr, end='', flush=True)
                        self._write(f.read(512), True)
                        response = self.serial.read()
                        if response == b'U':
                            f.seek(512)
                            text = stylize('OK', Style(color=Color.GREEN))
                            print(text, file=stderr)
                            if self._wait_power:
                                text = stylize('You may release the power switch.', Style(color=Color.BRIGHT_YELLOW))
                                print(text, file=stderr)
                            self.change_baudrate(1500000 if self._fast else 115200)
                            self.memory_load(f, text='Loading rest of bootstrap...')
                            self._check_ok()
                        elif response == b'':
                            text = stylize('Timeout', Style(color=Color.YELLOW))
                            print(text, file=stderr)
                            remaining = 15871
                            with Progress(remaining, text='Trying standard bootstrap...') as bar:
                                while remaining > 0:
                                    sector = max(min(remaining, 0), 512)
                                    self._write(f.read(sector).ljust(sector, b'\0'))
                                    remaining -= sector
                                    bar.add(sector)
                            self._check_ok(False)
                            if self._wait_power:
                                text = stylize('You may release the power switch.', Style(color=Color.BRIGHT_YELLOW))
                                print(text, file=stderr)
                self.exec()
            except CommunicationError:
                raise
            except PowerLossError:
                text = stylize('Power lost', Style(color=Color.RED))
                print(text, file=stderr)
            else:
                break

    def attach(self, baudrate=115200):
        self.serial.baudrate = baudrate
        self._check_ok(True)

    def _reset(self, timeout: float=0.5):
        self.serial.rts = True
        old_timeout = self.serial.timeout
        self.serial.timeout = 0
        self.serial.read(4096)
        self.serial.timeout = old_timeout
        self.serial.rts = False
        sleep(timeout / 2)

    def _write(self, data, delay=False):
        self.serial.flushInput()
        self.serial.write(data)
        self.serial.flush()
        if delay:
            sleep(0.1)
        if self._wait_power and self.serial.cts:
            raise PowerLossError

    def _check_ok(self, delay=True):
        if delay:
            sleep(0.1)
        self.serial.write(b'\x00')
        response = self.serial.read(1)
        if response not in [b'U', b'\xAA']:
            raise CommunicationError

    def change_baudrate(self, baudrate, silent=False):
        if baudrate not in [115200, 1500000]:
            raise ValueError('Unsupported baudrate')
        if not silent:
            text = stylize(f'Switching to {baudrate} baud... ', Style(color=Color.YELLOW))
            print(text, file=stderr, end='', flush=True)
        self._write(b'-' if baudrate == 115200 else b'+', True)
        self.serial.baudrate = baudrate
        self._check_ok()
        if not silent:
            text = stylize('OK', Style(color=Color.GREEN))
            print(text, file=stderr)

    def memory_dump(self, length, address=None, file=None, text='Dumping memory...'):
        if file is None:
            file = BytesIO()

        if address is not None:
            self.address_set(address)

        if length > 0:
            with Progress(length, text=text) as bar:
                for _ in range(0, length, 64<<10):
                    chunk_length = min(length, 64<<10)
                    self.serial.write(b'md' + (chunk_length - 1).to_bytes(2, 'little'))
                    chunk = b''
                    for _ in range(0, chunk_length, 512):
                        sector_length = min(length, 512)
                        sector = self.serial.read(sector_length)
                        chunk += sector
                        length -= sector_length
                        bar.add(sector_length)
                    remote_crc32 = int.from_bytes(self.serial.read(4), 'little')
                    if remote_crc32 != crc32(chunk):
                        raise CommunicationError
                    file.write(chunk)

        if isinstance(file, BytesIO):
            return file.getvalue()
        return None

    def memory_load(self, file, address=None, text='Loading memory...'):
        if isinstance(file, (bytes, bytearray)):
            file = BytesIO(file)

        if address is not None:
            self.address_set(address)

        current_pos = file.tell()
        total_size = file.seek(0, SEEK_END)
        file.seek(current_pos)
        remaining = total_size - current_pos

        if remaining > 0:
            with Progress(remaining, text=text) as bar:
                while chunk := file.read(64<<10):
                    self.serial.write(b'ml' + (len(chunk) - 1).to_bytes(2, 'little'))
                    for sector in batched(chunk, 512):
                        self.serial.write(sector)
                        bar.add(len(sector))
                    remote_crc32 = int.from_bytes(self.serial.read(4), 'little')
                    if remote_crc32 != crc32(chunk):
                        raise CommunicationError

    def memory_size(self):
        self.serial.write(b'ms')
        memory_size = int.from_bytes(self.serial.read(4), 'little')
        return memory_size

    def address_get(self, absolute=False):
        self.serial.write(b'aG' if absolute else b'ag')
        address = int.from_bytes(self.serial.read(4), 'little')
        return address

    def address_set(self, address, absolute=False):
        self.serial.write((b'aS' if absolute else b'as') + address.to_bytes(4, 'little'))
        self._check_ok()

    def exec(self, address=None):
        if address is not None:
            self.address_set(address)
        self.change_baudrate(115200, True)
        self.serial.write(b'r')
