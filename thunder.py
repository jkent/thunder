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
from time import time

from cmd2 import with_argparser, Cmd, Color, stylize, Cmd2ArgumentParser
from prompt_toolkit.application import get_app
from prompt_toolkit.formatted_text import AnyFormattedText
from rich.style import Style
from serial import Serial

from thunder import Loader, Builder, Statusbar, Terminal, Thunder, hexdump, format_size, scan_size


class ThunderApp(Cmd):
    def __init__(self) -> None:
        super().__init__(
            auto_suggest=True,
            allow_cli_args=False,
            allow_redirection=False,
            enable_bottom_toolbar=True,
            persistent_history_file='thunder.history',
            refresh_interval=0.25,
            shortcuts={'?': 'help'},
        )

        self.scripts_add_to_history = False

        threading.excepthook = lambda e: self.add_alert(msg=self.format_exception(e.exc_value))

        Cmd.DEFAULT_CATEGORY = ''
        del Cmd.do_alias
        del Cmd.do_edit
        del Cmd.do_run_pyscript
        del Cmd.do_run_script
        del Cmd.do_macro
        del Cmd.do_shell
        del Cmd.do_shortcuts

        self.intro = (
            stylize("                                   \n"
                "  .-----------------------------.  \n" 
                "  | Welcome to the Thunder CLI! |  \n"
                "  '-----------------------------'  \n"
                "                                   ",
                style=Style(color=Color.BRIGHT_YELLOW, bgcolor=Color.BLACK, bold=True),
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

    def do_usb_reset(self, args):
        '''Performs a USB bus reset.'''
        self._thunder.usb_reset()

    @staticmethod
    def _bootstrap_parser() -> Cmd2ArgumentParser:
        parser = Cmd2ArgumentParser(description='bootstrap', add_help=False)
        parser.add_argument('-p', '--port', type=str, default=None,
                            help='serial port device')
        parser.add_argument('-r', '--rebuild', action='store_true', default=False,
                            help='rebuild thunder before booting')
        parser.add_argument('-n', '--now', action='store_true', default=False,
                            help='don\'t wait for CTS high state')
        parser.add_argument('-s', '--slow', action='store_true', default=False,
                            help='bootstrap at 115200 baud')
        return parser

    @with_argparser(_bootstrap_parser)
    def do_bootstrap(self, args):
        try:
            if self._thunder.loopback(b'alive') == bytearray(b'alive'):
                self.perror('Already bootstrapped!')
                return
        except RuntimeError as e:
            pass

        port = args.port or ('COM1:' if os.name == 'nt' else '/dev/ttyUSB0')
        serial = Serial(port)
        loader = Loader(serial)
        loader.bootstrap(not args.slow, not args.now)
        if not args.slow:
            loader.change_baudrate(1500000)
        builder = Builder('thunder')
        if not builder.binary.exists() or args.rebuild:
            builder.build(args.rebuild)
        self.pfeedback('Loading Thunder...', style='yellow')
        with builder.binary.open('rb') as f:
            loader.memory_load(f, 0)
        loader.exec(0)
        serial.close()

    @staticmethod
    def _mem_parser() -> Cmd2ArgumentParser:
        parser = Cmd2ArgumentParser(description='memory commands', add_help=False)
        subparsers = parser.add_subparsers(title='subcommands', dest='subcommand', required=True)

        dump_parser = subparsers.add_parser('dump', add_help=False,
                                            help='dump memory')
        dump_parser.add_argument('--file', '-f', type=Path,
                                 help='dump to file')
        dump_parser.add_argument('address', nargs='?', metavar='ADDRESS',
                                 type=lambda n: int(n, 0), default=None,
                                 help='starting address, defaults to mem base')
        dump_parser.add_argument('length', nargs='?', metavar='LENGTH',
                                 type=scan_size, default=None,
                                 help='number of bytes to dump')

        fill_parser = subparsers.add_parser('fill', add_help=False,
                                            help='fill memory with value')
        fill_parser.add_argument('address', nargs='?', metavar='ADDRESS',
                                 type=lambda n: int(n, 0), default=None,
                                 help='starting address, defaults to mem base')
        fill_parser.add_argument('length', nargs='?', metavar='LENGTH',
                                 type=scan_size, default=1<<20,
                                 help='number of bytes, defaults to 1 MiB')
        fill_parser.add_argument('value', nargs='?', metavar='BYTE',
                                 type=lambda n: int(n, 0), default=0x00,
                                 help='fill byte, defaults to 0x00')

        info_parser = subparsers.add_parser('info', add_help=False,
                                            help='show memory information')

        load_parser = subparsers.add_parser('load', add_help=False,
                                            help='load memory')
        load_parser.add_argument('-f', '--file', type=Path,
                                 help='load from file')
        load_parser.add_argument('address', nargs='?', metavar='ADDRESS',
                                 type=lambda n: int(n, 0), default=None,
                                 help='starting address, defaults to mem base')
        load_parser.add_argument('length', nargs='?', metavar='LENGTH',
                                 type=lambda n: int(n, 0), default=None,
                                 help='number of bytes to load, defaults to file size')
        return parser

    @with_argparser(_mem_parser)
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
                with Statusbar(f'Dumping memory to {args.file or 'console'}', length) as bar:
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
            with Statusbar(f'Filling memory with {args.value:02X}'):
                self._thunder.mem_fill(address, length, value)

        threading.Thread(target=task, daemon=True).start()

    def mem_info(self, args: argparse.Namespace):
        def task():
            with Statusbar('Fetching memory info'):
                info = self._thunder.mem_info()
                print(f'Base:       0x{info.base:08X}')
                print(f'Size:       {format_size(info.size)}')
                print(f'Reserved:   0x{info.working_base:08X}-0x{info.working_base + info.working_size:08X}')
        threading.Thread(target=task, daemon=True).start()

    def mem_load(self, args: argparse.Namespace):
        address = args.address or 0
        f = args.file.open('rb')
        length = args.length or os.fstat(f.fileno()).st_size

        def task():
            with f:
                remaining = length
                with Statusbar(f'Loading memory from {args.file}', length) as bar:
                    offset = 0
                    while chunk := f.read(min(remaining, 256<<10)):
                        self._thunder.mem_write(address + offset, chunk)
                        remaining -= len(chunk)
                        offset += len(chunk)
                        bar.add(len(chunk))

        threading.Thread(target=task, daemon=True).start()

    def do_power_off(self, args):
        self._thunder.power_off()

    @staticmethod
    def _reload_parser() -> Cmd2ArgumentParser:
        parser = Cmd2ArgumentParser(description='reload thunder', add_help=False)
        parser_exclusive_group = parser.add_mutually_exclusive_group(required=False)
        parser_exclusive_group.add_argument('-n', '--no-build', action='store_true', default=False,
                                            help='don\'t build unless necessary')
        parser_exclusive_group.add_argument('-r', '--rebuild', action='store_true', default=False,
                                            help='force a full rebuild')
        return parser

    @with_argparser(_reload_parser)
    def do_reload(self, args: argparse.Namespace):
        '''Builds and relaunches Thunder and Thunder CLI.'''
        builder = Builder('thunder')

        if not builder.binary.exists or not args.no_build:
            self.pfeedback('Building Thunder', style='yellow')
            try:
                os.environ['CLICOLOR_FORCE'] = '1'
                if builder.build(args.rebuild) != 0:
                    self.perror('Error building Thunder')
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

    @staticmethod
    def _exec_parser() -> Cmd2ArgumentParser:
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

    @with_argparser(_exec_parser)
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
    def _terminal_parser() -> Cmd2ArgumentParser:
        parser = Cmd2ArgumentParser(description='interactive terminal', add_help=False)
        parser.add_argument('-p', '--port', type=str, default=None,
                            help='serial port to connect terminal to')
        parser.add_argument('-b', '--baudrate', metavar='BAUD',
                            type=int, default=None,
                            help='serial baudrate')
        return parser

    @with_argparser(_terminal_parser)
    def do_terminal(self, args: argparse.Namespace):
        '''Starts an interactive terminal session.'''
        port = args.port or ('COM1:' if os.name == 'nt' else '/dev/ttyUSB0')
        baudrate = args.baudrate or 115200

        port = args.port or ('COM1:' if os.name == 'nt' else '/dev/ttyUSB0')
        serial = Serial(port, baudrate)
        Terminal(serial).run()
        serial.close()

if __name__ == '__main__':
    app = ThunderApp()
    sys.exit(app.cmdloop())
