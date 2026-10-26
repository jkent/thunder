#!/usr/bin/env python3
# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

import argparse
from serial import Serial
from thunder.loader import Loader
from thunder.builder import Builder
from thunder.terminal import Terminal

def main():
    parser = argparse.ArgumentParser('loader.py', 'Load and run projects via UART')
    parser.add_argument('-P', '--project', metavar='PROJ', default='thunder',
                        help='project to load, defaults to \'thunder\'')
    parser.add_argument('-b', '--build', action='store_true', default=False,
                        help='force building of a project')
    parser.add_argument('-p', '--port', metavar='PORT', default='/dev/ttyUSB0',
                        help='select serial port')
    parser.add_argument('-f', '--fast', action='store_true',
                        help='switch to 1.5 megabaud before loading')
    parser.add_argument('-w', '--wait-power', action='store_true', default=False,
                        help='use CTS to wait for power before booting')
    parser.add_argument('-t', '--terminal', action='store_true', default=False,
                        help='run a serial terminal after loading project')

    args = parser.parse_args()
    sp = Serial(args.port)

    loader = Loader(sp)
    loader.bootstrap(args.fast, args.wait_power)

    if args.fast:
        loader.change_baudrate(1500000)

    builder = Builder(args.project)
    builder.run(args.build)
    with open(builder.binary, 'rb') as f:
        loader.memory_load(f, 0)
    loader.run(0)

    if args.terminal:
        terminal = Terminal(loader.sp)
        terminal.run()

    sp.close()

if __name__ == '__main__':
    main()
