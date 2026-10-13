#!/usr/bin/env python3
# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

import argparse
from binascii import crc32
from itertools import batched
from os import fstat, path
from pathlib import Path
from serial import Serial
import struct
import subprocess
from sys import exit, stderr, stdout
from time import sleep


VERSION = [0, 0, 1, 'preview3']
ROOT_DIR = Path(path.dirname(__file__)).resolve()
TOOL_BINARY = Path(ROOT_DIR, 'buildDir', 'subprojects', 'uart_tool', 'uart_tool.bin')

class Progress:
    def __init__(self, total):
        self._total =  total or 1
        self._value = 0
        self._abort = False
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
    def set(self, value):
        self._value = value
        self.update()
    def add(self, increment):
        self._value += increment
        self.update()

class PowerLossException(Exception):
    pass

class UartTool:
    def __init__(self, port, baudrate, wait_power=False):
        if not TOOL_BINARY.exists():
            command = ['meson', 'setup', '--cross-file=arm-none-eabi.txt', 'buildDir', '--wipe']
            result = subprocess.check_call(command, cwd=ROOT_DIR)
            if result:
                exit(result)
            command = ['ninja', '-C', 'buildDir']
            result = subprocess.check_call(command, cwd=ROOT_DIR)
            if result:
                exit(result)

        self.sp = Serial(port, 19200, timeout=0.25)
        self.baudrate = baudrate
        self.sp.flushOutput()
        self.sp.flushInput()

        self.wait_power = wait_power
        if wait_power:
            while True:
                if self.sp.cts:
                    print('Waiting for device to power on... ', file=stderr, end='', flush=True)
                    while self.sp.cts:
                        sleep(0.1)
                    print('OK', file=stderr)
                    sleep(1)

                self.purge()
                try:
                    self.bootstrap()
                except PowerLossException:
                    print('Power lost...', file=stderr)
                else:
                    break
        else:
            self.purge()
            self.bootstrap()

    def purge(self):
        old_timeout = self.sp.timeout
        self.sp.timeout = 0
        self.sp.read(1000)
        self.sp.timeout = old_timeout

    def reset(self, timeout: float=0.5):
        self.sp.rts = True
        self.purge()
        self.sp.rts = False
        sleep(timeout / 2)

    def send(self, data):
        sum = 0x55
        data = len(data).to_bytes(1) + data
        for byte in data:
            sum += byte
        data += (sum & 0xff).to_bytes(1)
        self.sp.write(data)
        self.sp.flush()

    def recv(self):
        byte = self.sp.read(1)
        if not byte:
            return None
        sum = 0x55 + byte[0]
        data = self.sp.read(byte[0])
        if len(data) != byte[0]:
            return None
        for byte in data:
            sum += byte
        byte = self.sp.read(1)
        if not byte or sum & 0xff != byte[0]:
            return None
        return data

    def query_ok(self):
        sleep(0.1)
        self.send(b'?')
        return self.recv() == b'Ok'

    def set_early_baudrate(self, baudrate):
        baudrates = {
            19200:   {'clkgen': (39 << 4) | (1 << 1), 'brd': 11},
            38400:   {'clkgen': (39 << 4) | (1 << 1), 'brd':  5},
            57600:   {'clkgen': (39 << 4) | (1 << 1), 'brd':  3},
            115200:  {'clkgen': (39 << 4) | (1 << 1), 'brd':  1},
            230400:  {'clkgen': ( 4 << 4) | (1 << 1), 'brd':  7},
            460800:  {'clkgen': ( 4 << 4) | (1 << 1), 'brd':  3},
            614400:  {'clkgen': ( 4 << 4) | (1 << 1), 'brd':  2},
            921600:  {'clkgen': ( 4 << 4) | (1 << 1), 'brd':  1},
            1500000: {'clkgen': (15 << 4) | (0 << 1), 'brd':  0},
        }
        config = baudrates[baudrate]
        self.send(struct.pack('<4sHH', b'*b', config['clkgen'], config['brd']))
        self.sp.flush()
        sleep(0.1)
        self.sp.flushOutput()
        self.sp.flushInput()
        self.sp.baudrate = baudrate
        if not self.query_ok():
            print('Changing early baudrate failed', file=stderr)
            exit(1)

    def bootstrap(self):
        self.sp.baudrate = 19200
        self.reset()

        offset = 512
        print('Sending 512 byte bootstrap... ', file=stderr, end='', flush=True)
        with open(TOOL_BINARY, 'rb') as f:
            bin = f.read()
        data, bin = bin[:512], bin[512:]
        self.sp.write(data)
        self.sp.flush()
        if b'!' in self.sp.read():
            print('OK', file=stderr)
        else:
            print('Failed', file=stderr)
            if self.wait_power and self.sp.cts:
                raise PowerLossException
            offset = 16384
            print('Continuing with 16K bootstrap...', file=stderr)
            data, bin = bin[:15872].ljust(15872, b'\0'), bin[15872:]
            with Progress(len(data)) as bar:
                for chunk in batched(data, 512):
                    if self.wait_power and self.sp.cts:
                        raise PowerLossException
                    self.sp.write(chunk)
                    bar.add(len(chunk))
            self.sp.flush()
            if b'!' not in self.sp.read():
                print('16K bootstrap failed', file=stderr)
                exit(1)

        self.set_early_baudrate(self.baudrate)

        data = bin
        print('Continuing bootstrap...', file=stderr)
        self.send(struct.pack('<4sII', b'*l', offset, len(data)))

        if data:
            with Progress(len(data)) as bar:
                for chunk in batched(data, 512):
                    if self.wait_power and self.sp.cts:
                        raise PowerLossException
                    self.sp.write(chunk)
                    bar.add(len(chunk))
                self.sp.flush()
                sleep(0.1)
        else:
            sleep(0.1)

        self.sp.baudrate = 19200
        if not self.query_ok():
            print('Bootstrap failed to respond', file=stderr)
            if self.wait_power and self.sp.cts:
                raise PowerLossException

        self.set_baudrate(self.baudrate)

    def set_baudrate(self, baudrate):
        self.send(struct.pack('<16sI', b'Set baudrate', baudrate))
        self.sp.flush()
        sleep(0.1)
        self.sp.flushOutput()
        self.sp.flushInput()
        self.sp.baudrate = baudrate
        if not self.query_ok():
            print('Changing baudrate failed', file=stderr)
            exit(1)

    def dram_get_size(self):
        self.send(b'MSz ')
        return int.from_bytes(self.recv(), 'little')

    def memory_load(self, data, addr=0, chunk_size=512):
        size = len(data)
        self.send(struct.pack('<12sII', b'Mem write', addr, size))
        if size > chunk_size:
            with Progress(len(data)) as bar:
                for chunk in batched(data, chunk_size):
                    self.sp.write(chunk)
                    bar.add(len(chunk))
        else:
            self.sp.write(data)
        return crc32(data) == int.from_bytes(self.recv(), 'little')

    def memory_load_from_file(self, path_obj, addr: int=0):
        with path_obj.open('rb') as f:
            size = fstat(f.fileno()).st_size
            crc = 0
            print(f'Loading "{path_obj.name}" to 0x{addr:08X}-0x{addr + size:08X}', file=stderr)
            self.send(struct.pack('<12sII', b'Mem write', addr, size))
            with Progress(size) as bar:
                while chunk := f.read(512):
                    self.sp.write(chunk)
                    crc = crc32(chunk, crc)
                    bar.add(len(chunk))
            if crc != int.from_bytes(self.recv(), 'little'):
                print('Communication error!', file=stderr)
                exit(1)

    def set_cmdline(self, cmdline):
        self.send(struct.pack('<12s', b'Set cmdline') + cmdline.encode())

    def jump(self, addr: int=0):
        print(f'Jumping to entrypoint at 0x{addr:08X}', file=stderr)
        self.send(struct.pack('<8sI', b'Execute', addr))

    def terminal(self, baudrate=None):
        from serial.tools.miniterm import Miniterm

        if baudrate:
            self.sp.baudrate = self.baudrate = baudrate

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
    parser.add_argument('-b', '--baud', metavar='BUAD', type=int, default=115200,
                        help='Select baudrate.')
    parser.add_argument('-w', '--wait-power', action='store_true', default=False,
                        help='Use CTS to detect power state before booting.')
    parser.add_argument('-l', '--load', action='append', nargs=2, metavar=('ADDR', 'PATH'),
                        help='Load binary to specified address. (can use multiple times)')
    parser.add_argument('-c', '--cmdline', metavar='CMDLINE', type=str,
                        help='Supply a command line in ATAGs.')
    parser.add_argument('-x', '--execute', metavar='ADDR', type=lambda s: int(s, 0),
                        help='Execute address.')
    parser.add_argument('-t', '--terminal', action='store_true', default=False,
                        help='Start an interactive terminal.')
    parser.add_argument('--terminal-baud', metavar='BUAD', type=int, default=115200,
                        help='Set the buadrate to be used with the terminal.')

    args = parser.parse_args()

    uart_tool = UartTool(args.port, args.baud, args.wait_power)

    if args.load is not None:
        for addr, path_str in args.load:
            path_obj = Path(path_str)
            if not path_obj.exists():
                print(f'Path does not exist: "{path_str}"')
                exit(1)
            uart_tool.memory_load_from_file(path_obj, int(addr, 0))

    if args.execute is not None:
        if args.terminal:
            uart_tool.set_baudrate(args.terminal_baud)
        uart_tool.jump(args.execute)

    if args.terminal:
        uart_tool.terminal(args.terminal_baud)

    uart_tool.sp.close()


if __name__ == '__main__':
    main()
