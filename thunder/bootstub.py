# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

from io import BytesIO
from itertools import batched
from os import path, SEEK_CUR, SEEK_END
from sys import stderr
from time import sleep
from zlib import crc32

from .builder import Builder
from .progress import Progress


class PowerLossException(Exception):
    pass

class CommunicationError(Exception):
    pass

class BootStub:
    def __init__(self, sp):
        self.builder = Builder('bootstub')
        self.builder.run()
        self.sp = sp
        self.sp.timeout = 0.5
        self._wait_power = False
        self._use_crc32 = True

    def bootstrap(self, fast=True, wait_power=False):
        self._wait_power = wait_power
        while True:
            if self._wait_power and self.sp.cts:
                print('Waiting for device to power on... ', file=stderr, end='', flush=True)
                while self.sp.cts:
                    sleep(0.1)
                print('OK', file=stderr)
                sleep(0.5)

            try:
                self.sp.baudrate = 19200
                self._reset()
                with open(self.builder.binary, 'rb') as f:
                    self._write(f.read(1).ljust(1, b'\0'), True)
                    response = self.sp.read()
                    if response == b'':
                        print('Trying tiny bootstrap... ', file=stderr, end='', flush=True)
                        self._write(f.read(512).ljust(512, b'\0'), True)
                        response = self.sp.read()
                        if response == b'U':
                            print('OK', file=stderr)
                            f.seek(-1, SEEK_CUR)

                            self.change_baudrate(1500000 if fast else 115200)
                            print('Loading rest of bootstrap...', file=stderr)
                            self.memory_load(f)
                        elif response == b'':
                            print('Timeout, trying standard bootstrap...', file=stderr)
                            remaining = 15871
                            with Progress(remaining) as bar:
                                while remaining > 0:
                                    sector = max(min(remaining, 0), 512)
                                    self._write(f.read(sector).ljust(sector, b'\0'))
                                    remaining -= 512
                                    bar.add(512)
                            self._check_ok(False)
                self.run()
                #self._check_ok()
            except CommunicationError:
                print('Communication error', file=stderr)
                exit(1)
            except PowerLossException:
                print('Power lost...', file=stderr)
            else:
                break

    def attach(self, baudrate=115200):
        self.sp.baudrate = baudrate
        self._check_ok(True)

    def _reset(self, timeout: float=0.5):
        self.sp.rts = True
        old_timeout = self.sp.timeout
        self.sp.timeout = 0
        self.sp.read(4096)
        self.sp.timeout = old_timeout
        self.sp.rts = False
        sleep(timeout / 2)

    def _write(self, data, delay=False):
        self.sp.flushInput()
        self.sp.write(data)
        self.sp.flush()
        if delay:
            sleep(0.1)
        if self._wait_power and self.sp.cts:
            raise PowerLossException

    def _check_ok(self, delay=True):
        if delay:
            sleep(0.1)
        self.sp.write(b'\x00')
        response = self.sp.read(1)
        if response not in [b'U', b'\xAA']:
            raise CommunicationError

    def change_baudrate(self, baudrate, silent=False):
        if baudrate not in [115200, 1500000]:
            raise ValueError('Unsupported baudrate')
        if not silent:
            print(f'Switching to {baudrate} baud... ', file=stderr, end='', flush=True)
        self._write(b'-' if baudrate == 115200 else b'+', True)
        self.sp.baudrate = baudrate
        self._check_ok()
        if not silent:
            print('OK', file=stderr)

    def memory_dump(self, length, address=None, file=None):
        if file is None:
            file = BytesIO()

        if address is not None:
            self.address_set(address)

        if length > 0:
            with Progress(length) as bar:
                for _ in range(0, length, 64<<10):
                    chunk_length = min(length, 64<<10)
                    self.sp.write(b'md' + (chunk_length - 1).to_bytes(2, 'little'))
                    chunk = b''
                    for _ in range(0, chunk_length, 512):
                        sector_length = min(length, 512)
                        sector = self.sp.read(sector_length)
                        chunk += sector
                        length -= sector_length
                        bar.add(sector_length)
                    if self._use_crc32:
                        remote_crc32 = int.from_bytes(self.sp.read(4), 'little')
                        if remote_crc32 != crc32(chunk):
                            raise CommunicationError
                    file.write(chunk)

        if isinstance(file, BytesIO):
            return file.getvalue()
        return None

    def memory_load(self, file, address=None):
        if isinstance(file, (bytes, bytearray)):
            file = BytesIO(file)

        if address is not None:
            self.address_set(address)

        current_pos = file.tell()
        total_size = file.seek(0, SEEK_END)
        file.seek(current_pos)
        remaining = total_size - current_pos

        if remaining > 0:
            with Progress(remaining) as bar:
                while chunk := file.read(64<<10):
                    self.sp.write(b'ml' + (len(chunk) - 1).to_bytes(2, 'little'))
                    for sector in batched(chunk, 512):
                        self.sp.write(sector)
                        bar.add(len(sector))
                    if self._use_crc32:
                        remote_crc32 = int.from_bytes(self.sp.read(4), 'little')
                        if remote_crc32 != crc32(chunk):
                            raise CommunicationError

    def memory_size(self):
        self.sp.write(b'ms')
        memory_size = int.from_bytes(self.sp.read(4), 'little')
        return memory_size

    def address_get(self, absolute=False):
        self.sp.write(b'aG' if absolute else b'ag')
        address = int.from_bytes(self.sp.read(4), 'little')
        return address

    def address_set(self, address, absolute=False):
        self.sp.write((b'aS' if absolute else b'as') + address.to_bytes(4, 'little'))
        self._check_ok()

    def run(self, address=None):
        if address is not None:
            self.address_set(address)
        self.change_baudrate(115200, True)
        self.sp.write(b'r')
