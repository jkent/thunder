#!/usr/bin/env python3
# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

import argparse
import os
import subprocess
from itertools import batched
from pathlib import Path
from sys import exit, stderr
from time import sleep
from zlib import crc32

from serial import Serial


ROOT_DIR = Path(os.path.dirname(__file__)).resolve()
STUB_BINARY = Path(ROOT_DIR, 'buildDir.bootstub', 'subprojects', 'bootstub', 'bootstub.bin')

class Progress:
    def __init__(self, total):
        self._total =  total or 1
        self._value = 0
    def __enter__(self):
        return self
    def __exit__(self, exc_type, exc_val, exc_tb):
        if exc_type is None:
            self._value = self._total
            self.update()
        if self._value > 0:
            print(file=stderr)
        return False
    def update(self):
        percent = int((self._value / self._total) * 100)
        bar = '#' * (percent // 2) + '-' * (50 - (percent // 2))
        stderr.write(f'\r[{bar}] {percent: 3d}%')
        stderr.flush()
    def add(self, increment):
        self._value += increment
        self.update()

class PowerLossException(Exception):
    pass

class CommunicationError(Exception):
    pass

class UartBoot:
    def __init__(self, port, fast=False, wait_power=False):
        if not STUB_BINARY.exists():
            command = ['./build.sh', 'bootstub']
            result = subprocess.check_call(command, cwd=ROOT_DIR)
            if result:
                exit(result)
            assert(STUB_BINARY.exists())

        self.sp = Serial(port, 19200, timeout=0.25)
        self.fast = fast
        self.wait_power = wait_power
        while True:
            if self.wait_power and self.sp.cts:
                print('Waiting for device to power on... ', file=stderr, end='', flush=True)
                while self.sp.cts:
                    sleep(0.1)
                print('OK', file=stderr)
                sleep(0.5)

            try:
                self.bootstrap()
            except PowerLossException:
                print('Power lost...', file=stderr)
            else:
                break

    def reset(self, timeout: float=0.5):
        self.sp.rts = True
        old_timeout = self.sp.timeout
        self.sp.timeout = 0
        self.sp.read(4096)
        self.sp.timeout = old_timeout
        self.sp.rts = False
        sleep(timeout / 2)

    def bootstrap(self):
        self.sp.baudrate = 19200
        self.reset()

        offset = 512
        print('Trying 512 byte bootstrap... ', file=stderr, end='', flush=True)
        with open(STUB_BINARY, 'rb') as f:
            if self.uart_boot(f, 1):
                print('OK')
            else:
                print('Incomplete\nContinuing with 16 KiB bootstrap...', file=stderr)
                if not self.uart_boot(f, 31):
                    raise CommunicationError
            self.sp.baudrate = 115200
            self.query_ok()
            self.load_remaining(f)
            self.sp.write(b'r')

    def check_power(self):
        if self.wait_power and self.sp.cts:
            raise PowerLossException

    def uart_boot(self, file, chunks):
        if chunks > 1:
            with Progress(chunks) as bar:
                while bar._value < bar._total:
                    self.sp.write(file.read(512).ljust(512, b'\0'))
                    self.check_power()
                    bar.add(1)
        else:
            self.sp.write(file.read(512).ljust(512, b'\0'))
            self.check_power()
        return self.sp.read(2) == b'U'

    def query_ok(self):
        sleep(0.1)
        self.sp.write(b'?')
        if self.sp.read() != b'!':
            raise CommunicationError

    def load_remaining(self, file):
        current_pos = file.tell()
        total_size = file.seek(0, os.SEEK_END)
        file.seek(current_pos)
        remaining = total_size - current_pos
        if remaining == 0:
            return

        if self.fast:
            self.set_baudrate(1500000)

        print('Loading rest of bootstub...', file=stderr)
        with Progress(remaining) as bar:
            while chunk := file.read(64 << 10):
                self.sp.write(b'c' + (len(chunk) - 1).to_bytes(2, 'little'))
                for sector in batched(chunk, 512):
                    self.sp.write(sector)
                    bar.add(len(sector))
                remote_crc32 = int.from_bytes(self.sp.read(4), 'little')
                if remote_crc32 != crc32(chunk):
                    raise CommunicationError

        if self.sp.baudrate != 115200:
            self.set_baudrate(115200)

    def set_baudrate(self, baudrate):
        if baudrate not in [115200, 1500000]:
            raise ValueError('Unsupported baudrate')
        print(f'Switching to {baudrate} baud... ', file=stderr, end='', flush=True)
        self.sp.write(b'-' if baudrate == 115200 else b'+')
        self.sp.flush()
        self.sp.baudrate = baudrate
        self.query_ok()
        print('OK', file=stderr)

    def terminal(self):
        from serial.tools.miniterm import Miniterm

        miniterm = Miniterm(
            self.sp,
            echo=False,
            eol='crlf',
            filters=['direct']
        )
        miniterm.set_rx_encoding('utf-8')
        miniterm.set_tx_encoding('utf-8')
        miniterm.start()

        try:
            miniterm.join(True)
        finally:
            miniterm.close()
            print('')

def main():
    parser = argparse.ArgumentParser('uart_tool.py', 'Load and run binaries')
    parser.add_argument('-p', '--port', metavar='PORT', default='/dev/ttyUSB0',
                        help='Select serial port.')
    parser.add_argument('-f', '--fast', action='store_true',
                        help='Switch to 1.5 Megabaud.')
    parser.add_argument('-w', '--wait-power', action='store_true', default=False,
                        help='Use CTS to detect power state before booting.')

    args = parser.parse_args()

    uart_tool = UartBoot(args.port, args.fast, args.wait_power)
    uart_tool.terminal()

    uart_tool.sp.close()

if __name__ == '__main__':
    main()
