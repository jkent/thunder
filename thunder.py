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
from types import SimpleNamespace

from cmd2 import with_argparser, Cmd, Color, stylize, Cmd2ArgumentParser, Settable
from prompt_toolkit.application import get_app
from prompt_toolkit.formatted_text import AnyFormattedText
from prompt_toolkit.shortcuts import confirm
from rich.style import Style
from serial import Serial

from thunder import Loader, Builder, Statusbar, Terminal, Thunder, ThunderError, hexdump, format_size, scan_size
from thunder.loader import CommunicationError


class ThunderApp(Cmd):
    def __init__(self):
        super().__init__(
            auto_suggest=True,
            allow_cli_args=False,
            allow_redirection=False,
            enable_bottom_toolbar=True,
            persistent_history_file='thunder.history',
            refresh_interval=0.25,
        )

        self.scripts_add_to_history = False

        threading.excepthook = lambda e: self.add_alert(msg=self.format_exception(e.exc_value))

        Cmd.DEFAULT_CATEGORY = ''
        del Cmd.do_alias
        del Cmd.do_edit
        del Cmd.do_run_pyscript
        Cmd.run_script = Cmd.do_run_script
        del Cmd.do_run_script
        del Cmd.do_macro

        self.remove_settable('allow_style')
        self.remove_settable('echo')
        self.remove_settable('editor')
        self.remove_settable('max_column_completion_results')
        self.remove_settable('max_completion_table_items')
        self.remove_settable('scripts_add_to_history')
        self.remove_settable('timing')
        self.remove_settable('traceback_show_locals')
        self.remove_settable('traceback_width')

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
        self.prompt = stylize("Thunder> ", style=Color.BRIGHT_YELLOW)

        self._toolbar = None
        self._toolbar_last_switch = time()
        self._toolbar_lock = threading.Lock()

        self._thunder = Thunder()

        self._nand_lock = threading.Lock()
        self._nand_abort = threading.Event()

        self.settings = SimpleNamespace({'platform': 'didj'})
        self.add_settable(Settable('platform', str, 'Current platform to use', self.settings, choices=['didj', 'nc600'], onchange_cb=lambda *_: self.save_settings()))

        if os.path.exists('settings.txt'):
            self.run_script('settings.txt')

    def save_settings(self):
        with open('settings.txt', 'w') as f:
           for key, value in sorted(vars(self.settings).items()):
                value = str(vars(self.settings)[key])
                f.write(f'set {key} {str(value)}\n')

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
        parser.add_argument('-a', '--attach', action='store_true', default=False,
                            help='attach to an already running loader')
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
        except RuntimeError:
            pass

        port = args.port or ('COM1:' if os.name == 'nt' else '/dev/ttyUSB0')
        serial = Serial(port)
        loader = Loader(serial, self.settings.platform, not args.slow, not args.now)
        try:
            if args.attach:
                loader.attach()
            else:
                loader.bootstrap()
            if not args.slow:
                loader.change_baudrate(1500000, True)
            builder = Builder('thunder', self.settings.platform)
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
        """Runs the specified address on the target device."""
        address = args.address or 0
        cmdline = args.cmdline or None

        if args.terminal:
            port = args.port or ('COM1:' if os.name == 'nt' else '/dev/ttyUSB0')
            serial = Serial(port, 115200)
        self._thunder.exec(address, cmdline)
        if args.terminal:
            if args.baudrate is not None:
                serial.baudrate = args.baudrate
            Terminal(serial).run()
            serial.close()

    def do_gpioscan(self, args):
        """Simple tool to identify device GPIOs"""
        saved_gpioa_out = self._thunder.reg_read(32, 0xC000A000)
        saved_gpioa_outenb = self._thunder.reg_read(32, 0xC000A004)
        saved_gpiob_out = self._thunder.reg_read(32, 0xC000A040)
        saved_gpiob_outenb = self._thunder.reg_read(32, 0xC000A044)
        saved_gpioc_out = self._thunder.reg_read(32, 0xC000A080)
        saved_gpioc_outenb = self._thunder.reg_read(32, 0xC000A084)

        self._thunder.reg_write(32, 0xC000A000, 0x00000000)
        self._thunder.reg_write(32, 0xC000A004, 0xffffffff)
        self._thunder.reg_write(32, 0xC000A040, 0x00000000)
        self._thunder.reg_write(32, 0xC000A044, 0xffffffff)
        self._thunder.reg_write(32, 0xC000A080, 0x00000000)
        self._thunder.reg_write(32, 0xC000A084, 0xffffffff)

        stop = threading.Event()
        update = threading.Event()

        high = 127
        low = 0

        def task():
            def genmask(high, low):
                width = high - low + 1
                return ((1 << width) - 1) << low

            value = 0
            update.set()
            while not stop.is_set():
                if update.is_set():
                    value = genmask(high, low)
                    update.clear()
                self._thunder.reg_write(32, 0xC000A000, value & 0xFFFFFFFF)
                self._thunder.reg_write(32, 0xC000A040, (value >> 32) & 0xFFFFFFFF)
                self._thunder.reg_write(32, 0xC000A080, (value >> 64) & 0xFFFFFFFF)
                self._thunder.reg_write(32, 0xC0019000, 1)
                self._thunder.reg_write(32, 0xC0019008, (value >> 96) & 0xFFFFFFFF)
                self._thunder.reg_write(32, 0xC0019008, 0)
                self._thunder.reg_write(32, 0xC0019000, 0)
                sleep(0.1)
                self._thunder.reg_write(32, 0xC000A000, 0)
                self._thunder.reg_write(32, 0xC000A040, 0)
                self._thunder.reg_write(32, 0xC000A080, 0)
                self._thunder.reg_write(32, 0xC0019000, 1)
                self._thunder.reg_write(32, 0xC0019004, 0xFFFFFFFF)
                self._thunder.reg_write(32, 0xC0019004, 0)
                self._thunder.reg_write(32, 0xC0019000, 0)
                sleep(0.1)

        thread = threading.Thread(target=task, daemon=True)
        thread.start()

        try:
            input('Find a GPIO that is toggling and then press enter.')

            while low != high:
                half = (high - low) // 2 + 1
                low += half
                update.set()
                if not confirm('Is the GPIO toggling?'):
                    low -= half
                    high -= half

            if low < 32:
                print(f'Pin is GPIOA{low}')
            elif low < 64:
                print(f'Pin is GPIOB{low - 32}')
            elif low < 96:
                print(f'Pin is GPIOC{low - 64}')

        finally:
            stop.set()
            thread.join()
            self._thunder.reg_write(32, 0xC000A000, saved_gpioa_out)
            self._thunder.reg_write(32, 0xC000A004, saved_gpioa_outenb)
            self._thunder.reg_write(32, 0xC000A040, saved_gpiob_out)
            self._thunder.reg_write(32, 0xC000A044, saved_gpiob_outenb)
            self._thunder.reg_write(32, 0xC000A080, saved_gpioc_out)
            self._thunder.reg_write(32, 0xC000A084, saved_gpioc_outenb)
            self._thunder.reg_write(32, 0xC0019000, 1)
            self._thunder.reg_write(32, 0xC0019004, 0)
            self._thunder.reg_write(32, 0xC0019008, 0)
            self._thunder.reg_write(32, 0xC0019000, 0)

    def do_busscan(self, args):
        stop = threading.Event()
        update = threading.Event()

        base = 0x80000000
        limit = 0xA8000000

        high = 25
        low = 0

        def task():
            def genmask(high, low):
                width = high - low + 1
                return ((1 << width) - 1) << low

            value = 0
            update.set()
            while not stop.is_set():
                if update.is_set():
                    value = base + genmask(high, low)
                    update.clear()
                self._thunder.reg_write(32, value, 0xFFFFFFFF)
                sleep(0.1)
                self._thunder.reg_write(32, value & 0xFC000000, 0)
                sleep(0.1)

        thread = threading.Thread(target=task, daemon=True)
        thread.start()

        try:
            while base < limit:
                if confirm('Is the chip select toggling?'):
                    break
                base += 0x4000000
                update.set()
            if base == limit:
                print('Bus not found')
                return
            print(f'Base is {base:08X}')

            while low != high:
                half = (high - low) // 2 + 1
                low += half
                update.set()
                if not confirm('Is the address pin toggling?'):
                    low -= half
                    high -= half
            print(f'The address pin is A{low}')

        finally:
            stop.set()
            thread.join()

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

        subparsers.add_parser('info', add_help=False,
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
        """Commands that act on DRAM."""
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

    def mem_info(self, _: argparse.Namespace):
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

        subparsers.add_parser('abort', add_help=False, help='abort NAND operation')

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
        erase_parser.add_argument('--yes-i-am-sure', action='store_true', default=False, dest='confirm',
                                  help='confirm action')
        erase_parser.add_argument('block', nargs='?', type=int, default=None,
                                  help='first block')
        erase_parser.add_argument('count', nargs='?', type=int, default=None,
                                  help='number of blocks')

        subparsers.add_parser('info', add_help=False,
                              help='show NAND information')

        load_parser = subparsers.add_parser('load', add_help=False,
                                            help='load NAND')
        load_parser.add_argument('-f', '--file', type=Path, required=True,
                                 help='load from file')
        load_parser.add_argument('-r', '--raw', action='store_true', default=False,
                                 help='load raw NAND sectors')
        load_parser.add_argument('address', nargs='?', type=lambda s: int(s, 0), default=0,
                                 help='byte address')

        subparsers.add_parser('scan', add_help=False,
                              help='rescan NAND chips')

        mark_good_parser = subparsers.add_parser('mark_good', add_help=False,
                                                 help='mark a bad block as good')
        mark_good_parser.add_argument('block', type=int,
                                      help='block number')

        return parser

    @with_argparser(nand_parser)
    def do_nand(self, args: argparse.Namespace):
        """Commands that act on NAND."""
        getattr(self, 'nand_' + args.subcommand)(args)

    def nand_abort(self, _: argparse.Namespace):
        if not self._nand_lock.locked():
            raise RuntimeError('no NAND operation in progress')
        self._nand_abort.set()

    def nand_dump(self, args: argparse.Namespace):
        if self._nand_lock.locked():
            raise RuntimeError('NAND is currently locked')

        with Statusbar('Fetching NAND info'):
            info = self._thunder.nand_info(args.chip_num)

        address = args.address or 0
        if args.file:
            length = args.length or (info.size - address)
            f = args.file.open('wb')
        else:
            length = args.length or info.page_size
            f = BytesIO()

        if address + length > info.size:
            self.perror('Attempt to read beyond end of NAND')
            return
        if address % info.page_size:
            self.perror('Address is not aligned to page size')
            return
        if length % info.page_size:
            self.perror('Length is not a multiple of page size')
            return

        first_page = address // info.page_size
        last_page = (address + length) // info.page_size

        def task():
            last_bad = None

            with f, self._nand_lock:
                with Statusbar(f'Dumping NAND to {args.file or 'console'}', length) as bar:
                    for page in range(first_page, last_page):
                        if self._nand_abort.is_set():
                            self._nand_abort.clear()
                            break
                        if args.raw:
                            chunk = self._thunder.nand_read_page(page, args.chip_num, args.raw)
                        else:
                            block = page // (info.block_size // info.page_size)
                            if block in info.bad_blocks:
                                if last_bad != block:
                                    self.add_alert(msg=stylize(f'Skipping bad block #{block}', Style(color=Color.YELLOW)))
                                    last_bad = block
                                    chunk = b'\xFF' * info.page_size
                            else:
                                try:
                                    chunk = self._thunder.nand_read_page(page, args.chip_num, args.raw)
                                except ThunderError:
                                    chunk = b'\xFF' * info.page_size
                                    self.add_alert(msg=stylize(f'Error reading page #{page}', Style(color=Color.RED)))
                        f.write(chunk)
                        bar.add(info.page_size)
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

        first_block = args.block or 0
        if args.block is not None:
            count = args.count or 1
        else:
            count = args.count or (info.size // info.block_size - first_block)

        if first_block + count > info.size // info.block_size:
            self.perror('Attempt erase beyond end of NAND')
            return

        last_block = first_block + count

        if not args.confirm and count > 1:
            self.perror(f'This will erase {count} blocks starting at block {first_block}.')
            self.poutput(f'Please confirm', style=Color.YELLOW)
            return

        def task():
            with Statusbar('Erasing NAND', count) as bar, self._nand_lock:
                for block in range(first_block, last_block):
                    if self._nand_abort.is_set():
                        self._nand_abort.clear()
                        break

                    if block in info.bad_blocks:
                        self.add_alert(msg=stylize(f'Skipping bad block #{block}', Style(color=Color.YELLOW)))
                        continue
                    try:
                        self._thunder.nand_erase_block(block, args.chip_num)
                    except ThunderError:
                        self.add_alert(msg=stylize(f'Error erasing block #{block}', Style(color=Color.RED)))
                    bar.add(1)

        threading.Thread(target=task, daemon=True).start()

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
        address = args.address or 0
        length = os.fstat(f.fileno()).st_size
        chunk_size = info.raw_page_size if args.raw else info.page_size

        if args.raw:
            length = int(length * (info.page_size / info.raw_page_size))

        if address + length > info.size:
            self.perror('Attempt to write beyond end of NAND')
            return
        if address % info.page_size:
            self.perror('Address is not aligned to page size')
            return

        first_page = address // info.page_size
        last_page = (address + length + info.page_size - 1) // info.page_size

        def task():
            last_bad = None

            with f, self._nand_lock:
                with Statusbar(f'Loading NAND from {args.file}', length) as bar:
                    for page in range(first_page, last_page):
                        if self._nand_abort.is_set():
                            self._nand_abort.clear()
                            break
                        chunk = f.read(chunk_size).ljust(chunk_size, b'\xFF')
                        block = page // (info.block_size // info.page_size)
                        if block in info.bad_blocks:
                            if last_bad != block:
                                self.add_alert(msg=stylize(f'Skipping bad block #{block}', Style(color=Color.YELLOW)))
                                last_bad = block
                        else:
                            try:
                                self._thunder.nand_write_page(page, chunk, args.chip_num, args.raw)
                            except ThunderError:
                                self.add_alert(msg=stylize(f'Error writing page #{page}', Style(color=Color.RED)))
                        bar.add(info.page_size)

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

    def do_power_off(self, _):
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
        """Builds and relaunches Thunder and Thunder CLI."""
        builder = Builder('thunder', self.settings.platform)

        if not builder.binary.exists or not args.no_build:
            self.pfeedback('Building Thunder', style=Color.YELLOW)
            try:
                os.environ['CLICOLOR_FORCE'] = '1'
                builder.build(args.rebuild)
            except Exception as e:
                self.pexcept(e)

        try:
            self.pfeedback('Reloading Thunder', style=Color.YELLOW)
            with builder.binary.open('rb') as f:
                remaining = os.fstat(f.fileno()).st_size
                offset = 0
                while chunk := f.read(min(remaining, 256<<10)):
                    self._thunder.mem_write(offset, chunk)
                    remaining -= len(chunk)
                    offset += len(chunk)
            self._thunder.exec(0)
        except Exception:
            self.perror('Error reloading Thunder')

        self.pfeedback('Relaunching CLI', style=Color.YELLOW)
        atexit.register(lambda: os.execv(sys.executable, [sys.executable] + sys.argv))
        self._persist_history()
        return True

    def do_reset(self, _):
        """Performs a USB bus reset."""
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

    @with_argparser(terminal_parser)
    def do_terminal(self, args: argparse.Namespace):
        """Starts an interactive terminal session."""
        port = args.port or ('COM1:' if os.name == 'nt' else '/dev/ttyUSB0')
        baudrate = args.baudrate or 115200
        serial = Serial(port, baudrate)
        serial.rts = False
        Terminal(serial).run()
        serial.close()

if __name__ == '__main__':
    app = ThunderApp()
    sys.exit(app.cmdloop())
