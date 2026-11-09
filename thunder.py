#!/usr/bin/env python3
# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

import argparse
import atexit
import io
import os
import sys
import threading
from io import BytesIO
from pathlib import Path
from time import sleep, time

from cmd2 import with_argparser, Cmd, Color, stylize, Cmd2ArgumentParser
from prompt_toolkit.application import get_app
from prompt_toolkit.formatted_text import AnyFormattedText
from rich.style import Style
from serial import Serial

from thunder import Loader, Builder, Statusbar, Terminal, Thunder, hexdump, format_size, scan_size
from thunder.loader import CommunicationError


class ThunderApp(Cmd):
    def __init__(self) -> None:
        super().__init__(
            auto_suggest=True,
            allow_cli_args=False,
            allow_redirection=False,
            enable_bottom_toolbar=True,
            persistent_history_file='thunder.history',
            refresh_interval=0.25,
            #shortcuts={'?': 'help'},
        )

        self.scripts_add_to_history = False

        threading.excepthook = lambda e: self.add_alert(msg=self.format_exception(e.exc_value))

        Cmd.DEFAULT_CATEGORY = ''
        del Cmd.do_alias
        del Cmd.do_edit
        del Cmd.do_run_pyscript
        del Cmd.do_run_script
        #del Cmd.do_macro
        #del Cmd.do_shell
        #del Cmd.do_shortcuts

        self.intro = (
            stylize("                                   \n"
                "  .-----------------------------.  \n" 
                "  | Welcome to the Thunder CLI! |  \n"
                "  '-----------------------------'  \n"
                "                                   ",
                style=Style(color=Color.BRIGHT_YELLOW, bold=True),
            ) + "\n"
                "Type \"help\" for a list of commands\n"
        )
        self.prompt = (
            stylize(
                "Thunder> ",
                style=Style(color=Color.BRIGHT_YELLOW, bgcolor=Color.DEFAULT)
            )
        )

        self._toolbar = None
        self._toolbar_last_switch = time()
        self._toolbar_lock = threading.Lock()

        self._thunder = Thunder()

        self._nand_lock = threading.Lock()
        self._nand_abort = threading.Event()

    def get_bottom_toolbar(self) -> AnyFormattedText:
        if self._toolbar is None or self._toolbar.is_done() or time() > self._toolbar_last_switch + 2:
            self._toolbar = Statusbar.next_task()
            self._toolbar_last_switch = time()

        status, progress = self._toolbar.get_items() if self._toolbar else ('', '')

        cols = get_app().output.get_size().columns
        spacer_size = cols - len(status) - len(progress)
        if spacer_size < 1:
            spacer_size = 1
        spacer = ' ' * spacer_size

        return [('bg:ansibrightgreen ansiblack bold', status + spacer + progress)]

    @staticmethod
    def bootstrap_parser() -> Cmd2ArgumentParser:
        parser = Cmd2ArgumentParser(description='bootstrap', add_help=False)
        parser.add_argument('-p', '--port', type=str, default=None,
                            help='serial port device')
        parser.add_argument('-r', '--rebuild', action='store_true', default=False,
                            help='rebuild thunder before booting')
        parser.add_argument('-n', '--now', action='store_true', default=False,
                            help='don\'t wait for CTS high state')
        parser.add_argument('-s', '--slow', action='store_true', default=False,
                            help='bootstrap at 115200 baud')
        parser.add_argument('-t', '--terminal', action='store_true', default=False,
                            help='run a terminal after bootstrap')
        return parser

    @with_argparser(bootstrap_parser)
    def do_bootstrap(self, args):
        try:
            if self._thunder.loopback(b'alive') == bytearray(b'alive'):
                self.perror('Already bootstrapped!')
                return
        except RuntimeError as e:
            pass

        port = args.port or ('COM1:' if os.name == 'nt' else '/dev/ttyUSB0')
        serial = Serial(port)
        loader = Loader(serial, not args.slow, not args.now)
        try:
            loader.bootstrap()
            if not args.slow:
                loader.change_baudrate(1500000, True)
            builder = Builder('thunder')
            builder.build(args.rebuild)
            with builder.binary.open('rb') as f:
                loader.memory_load(f, 0, text='Loading Thunder...')
            loader.exec(0)
        except CommunicationError:
            self.perror('Communication error')
        else:
            if args.terminal:
                Terminal(serial).run()
        finally:
            serial.close()

    @staticmethod
    def exec_parser() -> Cmd2ArgumentParser:
        parser = Cmd2ArgumentParser(description='execute address', add_help=False)
        parser.add_argument('-p', '--port', type=str, default=None,
                            help='serial port to connect terminal to')
        parser.add_argument('-c', '--cmdline', metavar='TEXT',
                            type=str, default=None,
                            help='Linux Kernel command line')
        parser.add_argument('-t', '--terminal', action='store_true', default=False,
                            help='start an interactive terminal')
        parser.add_argument('-b', '--baudrate', metavar='BAUD',
                            type=int, default=None,
                            help='set the baudrate for an interactive terminal')
        parser.add_argument('address', nargs='?', metavar='ADDRESS',
                            type=lambda n: int(n, 0), default=None, help='run address')

        return parser

    @with_argparser(exec_parser)
    def do_exec(self, args: argparse.Namespace):
        '''Runs the specified address on the target device.'''
        address = args.address or 0
        cmdline = args.cmdline or None

        port = args.port or ('COM1:' if os.name == 'nt' else '/dev/ttyUSB0')
        serial = Serial(port, 115200)
        self._thunder.exec(address, cmdline)
        if args.terminal:
            if args.baudrate is not None:
                serial.baudrate = args.baudrate
            Terminal(serial).run()
        serial.close()

    @staticmethod
    def mem_parser() -> Cmd2ArgumentParser:
        parser = Cmd2ArgumentParser(description='DRAM commands', add_help=False)
        subparsers = parser.add_subparsers(title='subcommands', dest='subcommand', required=True)

        dump_parser = subparsers.add_parser('dump', add_help=False,
                                            help='dump DRAM')
        dump_parser.add_argument('--file', '-f', type=Path,
                                 help='dump to file')
        dump_parser.add_argument('address', nargs='?', metavar='ADDRESS',
                                 type=lambda n: int(n, 0), default=None,
                                 help='starting address, defaults to DRAM base')
        dump_parser.add_argument('length', nargs='?', metavar='LENGTH',
                                 type=scan_size, default=None,
                                 help='number of bytes to dump')

        fill_parser = subparsers.add_parser('fill', add_help=False,
                                            help='fill DRAM with value')
        fill_parser.add_argument('address', nargs='?', metavar='ADDRESS',
                                 type=lambda n: int(n, 0), default=None,
                                 help='starting address, defaults to DRAM base')
        fill_parser.add_argument('length', nargs='?', metavar='LENGTH',
                                 type=scan_size, default=1<<20,
                                 help='number of bytes, defaults to 1 MiB')
        fill_parser.add_argument('value', nargs='?', metavar='BYTE',
                                 type=lambda n: int(n, 0), default=0x00,
                                 help='fill byte, defaults to 0x00')

        info_parser = subparsers.add_parser('info', add_help=False,
                                            help='show DRAM information')

        load_parser = subparsers.add_parser('load', add_help=False,
                                            help='load DRAM')
        load_parser.add_argument('-f', '--file', type=Path,
                                 help='load from file')
        load_parser.add_argument('address', nargs='?', metavar='ADDRESS',
                                 type=lambda n: int(n, 0), default=None,
                                 help='starting address, defaults to DRAM base')
        load_parser.add_argument('length', nargs='?', metavar='LENGTH',
                                 type=lambda n: int(n, 0), default=None,
                                 help='number of bytes to load, defaults to file size')
        return parser

    @with_argparser(mem_parser)
    def do_mem(self, args: argparse.Namespace):
        '''Commands that act on DRAM.'''
        getattr(self, 'mem_' + args.subcommand)(args)

    def mem_dump(self, args):
        if args.file is not None:
            f = args.file.open('wb')
            length = args.length or (32 << 20)
        else:
            f = BytesIO()
            length = args.length or 256
        address = args.address or 0

        def task():
            with f:
                remaining = length
                with Statusbar(f'Dumping DRAM to {args.file or 'console'}', length) as bar:
                    for offset in range(0, length, 256<<10):
                        increment = min(remaining, 256<<10)
                        f.write(self._thunder.mem_read(address + offset, increment))
                        remaining -= increment
                        bar.add(increment)
                if isinstance(f, io.BytesIO):
                    f.seek(0)
                    self.ppaged(hexdump(f, address, length))

        if args.file is None:
            task()
            return

        threading.Thread(target=task, daemon=True).start()

    def mem_fill(self, args: argparse.Namespace):
        length = args.length or 256<<10
        address = args.address or 0
        value = args.value or 0xFF

        def task():
            with Statusbar(f'Filling DRAM with {args.value:02X}'):
                self._thunder.mem_fill(address, length, value)

        threading.Thread(target=task, daemon=True).start()

    def mem_info(self, args: argparse.Namespace):
        with Statusbar('Fetching DRAM info'):
            info = self._thunder.mem_info()
        print(f'          Base: 0x{info.base:08X}')
        print(f'          Size: {format_size(info.size)}')
        print(f'      Reserved: 0x{info.working_base:08X}-0x{info.working_base + info.working_size:08X}')

    def mem_load(self, args: argparse.Namespace):
        address = args.address or 0
        f = args.file.open('rb')
        length = args.length or os.fstat(f.fileno()).st_size

        def task():
            with f:
                remaining = length
                with Statusbar(f'Loading DRAM from {args.file}', length) as bar:
                    offset = 0
                    while chunk := f.read(min(remaining, 256<<10)):
                        self._thunder.mem_write(address + offset, chunk)
                        remaining -= len(chunk)
                        offset += len(chunk)
                        bar.add(len(chunk))

        threading.Thread(target=task, daemon=True).start()

    @staticmethod
    def nand_parser() ->Cmd2ArgumentParser:
        parser = Cmd2ArgumentParser(description='nand commands', add_help=False)
        parser.add_argument('-n', '--chip-num', type=int, default=0,
                            help='specify chip number')
        subparsers = parser.add_subparsers(title='subcommands', dest='subcommand', required=True)

        abort_parser = subparsers.add_parser('abort', add_help=False, help='abort NAND operation')

        dump_parser = subparsers.add_parser('dump', add_help=False,
                                            help='dump NAND')
        dump_parser.add_argument('-f', '--file', type=Path,
                                 help='dump to file')
        dump_parser.add_argument('-r', '--raw', action='store_true', default=False,
                                 help='dump raw NAND sectors')
        dump_parser.add_argument('address', nargs='?', type=lambda s: int(s, 0), default=0,
                                 help='byte address')
        dump_parser.add_argument('length', nargs='?', type=lambda s: int(s, 0), default=None,
                                 help='byte length')

        erase_parser = subparsers.add_parser('erase', add_help=False,
                                             help='erase NAND blocks')
        erase_parser.add_argument('block', type=int, default=None,
                                  help='first block')
        erase_parser.add_argument('count', nargs='?', type=int, default=1,
                                  help='number of blocks')

        info_parser = subparsers.add_parser('info', add_help=False,
                                            help='show NAND information')

        load_parser = subparsers.add_parser('load', add_help=False,
                                            help='load NAND')
        load_parser.add_argument('-f', '--file', type=Path, required=True,
                                 help='load from file')
        load_parser.add_argument('-r', '--raw', action='store_true', default=False,
                                 help='load raw NAND sectors')
        load_parser.add_argument('address', nargs='?', type=lambda s: int(s, 0), default=0,
                                 help='byte address')

        scan_parser = subparsers.add_parser('scan', add_help=False,
                                            help='rescan NAND chips')

        mark_good_parser = subparsers.add_parser('mark_good', add_help=False,
                                                 help='mark a bad block as good')
        mark_good_parser.add_argument('block', type=int,
                                      help='block number')

        return parser

    @with_argparser(nand_parser)
    def do_nand(self, args: argparse.Namespace):
        '''Commands that act on NAND.'''
        getattr(self, 'nand_' + args.subcommand)(args)

    def nand_abort(self, args: argparse.Namespace):
        if not self._nand_lock.locked():
            raise RuntimeError('no NAND operation in progress')
        self._nand_abort.set()

    def nand_dump(self, args: argparse.Namespace):
        if self._nand_lock.locked():
            raise RuntimeError('NAND is currently locked')

        with Statusbar('Fetching NAND info'):
            info = self._thunder.nand_info(args.chip_num)

        if args.file is None:
            f = BytesIO()
            if args.raw:
                length = args.length or info.raw_page_size
            else:
                length = args.length or info.page_size
        else:
            f = args.file.open('wb')
            if args.raw:
                length = args.length or info.raw_size
            else:
                length = args.length or info.size
        page_size = info.raw_page_size if args.raw else info.page_size

        def task():
            with f, self._nand_lock:
                address = args.address
                remaining = length
                with Statusbar(f'Dumping NAND to {args.file or 'console'}', length) as bar:
                    offset = address % page_size
                    if offset:
                        data = self._thunder.nand_read_page(address // page_size, args.chip_num, args.raw)
                        chunk = data[offset:min(remaining, page_size)]
                        f.write(chunk)
                        address += len(chunk)
                        remaining -= len(chunk)
                        bar.add(len(chunk))
                    for offset in range(address, address + remaining, page_size):
                        if self._nand_abort.is_set():
                            self._nand_abort.clear()
                            break
                        data = self._thunder.nand_read_page((address + offset) // page_size, args.chip_num, args.raw)
                        chunk = data[0:remaining]
                        f.write(chunk)
                        remaining -= len(chunk)
                        bar.add(len(chunk))
                if isinstance(f, io.BytesIO):
                    f.seek(0)
                    self.ppaged(hexdump(f, args.address, f.getbuffer().nbytes))

        if args.file is None:
            task()
            return

        threading.Thread(target=task, daemon=True).start()

    def nand_erase(self, args: argparse.Namespace):
        if self._nand_lock.locked():
            raise RuntimeError('NAND is currently locked')

        with Statusbar('Fetching NAND info'):
            info = self._thunder.nand_info(args.chip_num)

        with Statusbar('Erasing NAND', args.count):
            for block in range(args.block, args.block + args.count):
                self._thunder.nand_erase_block(block, args.chip_num)

    def nand_info(self, args: argparse.Namespace):
        if self._nand_lock.locked():
            raise RuntimeError('NAND is currently locked')

        with Statusbar('Fetching NAND info'):
            info = self._thunder.nand_info(args.chip_num)
        nand_id = info.chip_id.to_bytes(8, 'little').hex(' ').upper()
        if not info.size:
            self.perror('No NAND device or unknown ID. Try nand scan.')
        print(f'       NAND ID: {nand_id}')
        if info.size:
            print(f'          Size: {format_size(info.size)}')
            print(f'    Block size: {format_size(info.block_size)}')
            print(f'     Page size: {format_size(info.page_size)}')
            print(f'    Spare size: {format_size(info.spare_size)}')
            print(f'    Bad blocks: {' '.join(map(str, info.bad_blocks))}')

    def nand_load(self, args: argparse.Namespace):
        if self._nand_lock.locked():
            raise RuntimeError('NAND is currently locked')

        with Statusbar('Fetching NAND info'):
            info = self._thunder.nand_info(args.chip_num)

        f = args.file.open('rb')
        length = os.fstat(f.fileno()).st_size
        page_size = info.raw_page_size if args.raw else info.page_size

        def task():
            with f, self._nand_lock:
                address = args.address
                remaining = length
                with Statusbar(f'Loading NAND from {args.file}', length) as bar:
                    offset = address % page_size
                    if offset:
                        chunk = min(remaining, page_size - offset)
                        data = b'\xFF' * offset + f.read(chunk)
                        self._thunder.nand_write_page(address // page_size, data, args.chip_num, args.raw)
                        address += chunk
                        remaining -= chunk
                        bar.add(chunk)
                    for offset in range(address, address + remaining, page_size):
                        if self._nand_abort.is_set():
                            self._nand_abort.clear()
                            break
                        chunk = min(remaining, page_size)
                        data = f.read(chunk) + b'\xFF' * (page_size - chunk)
                        self._thunder.nand_write_page(address // page_size, data, args.chip_num, args.raw)
                        address += chunk
                        remaining -= chunk
                        bar.add(chunk)

        threading.Thread(target=task, daemon=True).start()

    def nand_scan(self, args: argparse.Namespace):
        if self._nand_lock.locked():
            raise RuntimeError('NAND is currently locked')

        with Statusbar('Rescaning NAND'):
            detected = self._thunder.nand_scan(args.chip_num)
            if detected:
                self.psuccess('NAND chip detected')
            else:
                self.perror('NAND chip not detected')

    def nand_mark_good(self, args: argparse.Namespace):
        if self._nand_lock.locked():
            raise RuntimeError('NAND is currently locked')

        self._thunder.nand_mark_good(args.block, args.chip_num)

    def do_power_off(self, args):
        self._thunder.power_off()

    @staticmethod
    def reload_parser() -> Cmd2ArgumentParser:
        parser = Cmd2ArgumentParser(description='reload thunder', add_help=False)
        parser_exclusive_group = parser.add_mutually_exclusive_group(required=False)
        parser_exclusive_group.add_argument('-n', '--no-build', action='store_true', default=False,
                                            help='don\'t build unless necessary')
        parser_exclusive_group.add_argument('-r', '--rebuild', action='store_true', default=False,
                                            help='force a full rebuild')
        return parser

    @with_argparser(reload_parser)
    def do_reload(self, args: argparse.Namespace):
        '''Builds and relaunches Thunder and Thunder CLI.'''
        builder = Builder('thunder')

        if not builder.binary.exists or not args.no_build:
            self.pfeedback('Building Thunder', style='yellow')
            try:
                os.environ['CLICOLOR_FORCE'] = '1'
                builder.build(args.rebuild)
            except Exception as e:
                self.pexcept(e)

        try:
            self.pfeedback('Reloading Thunder', style='yellow')
            with builder.binary.open('rb') as f:
                remaining = os.fstat(f.fileno()).st_size
                offset = 0
                while chunk := f.read(min(remaining, 256<<10)):
                    self._thunder.mem_write(offset, chunk)
                    remaining -= len(chunk)
                    offset += len(chunk)
            self._thunder.exec(0)
        except:
            self.perror('Error reloading Thunder')

        self.pfeedback('Relaunching CLI', style='yellow')
        atexit.register(lambda: os.execv(sys.executable, [sys.executable] + sys.argv))
        self._persist_history()
        return True

    def do_reset(self, args):
        '''Performs a USB bus reset.'''
        self._thunder.reset()

    @staticmethod
    def terminal_parser() -> Cmd2ArgumentParser:
        parser = Cmd2ArgumentParser(description='interactive terminal', add_help=False)
        parser.add_argument('-p', '--port', type=str, default=None,
                            help='serial port to connect terminal to')
        parser.add_argument('-b', '--baudrate', metavar='BAUD',
                            type=int, default=None,
                            help='serial baudrate')
        return parser

    def do_stress(self, args):
        from random import randbytes
        while True:
            try:
                data_out = randbytes(1<<20)
                data_in = self._thunder.loopback(data_out)
                assert data_out == data_in
            except AssertionError:
                print(len(data_out), len(data_in))
            print('.', end='', flush=True)

    @with_argparser(terminal_parser)
    def do_terminal(self, args: argparse.Namespace):
        '''Starts an interactive terminal session.'''
        port = args.port or ('COM1:' if os.name == 'nt' else '/dev/ttyUSB0')
        baudrate = args.baudrate or 115200
        serial = Serial(port, baudrate)
        Terminal(serial).run()
        serial.close()

if __name__ == '__main__':
    app = ThunderApp()
    sys.exit(app.cmdloop())
