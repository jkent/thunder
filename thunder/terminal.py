# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

from serial.tools.miniterm import Miniterm

class Terminal:
    def __init__(self, serial, baudrate=115200):
        serial.baudrate = baudrate
        self._term = Miniterm(
            serial,
            eol='lf',
            filters=['default']
        )
        self._term.set_rx_encoding('utf-8')
        self._term.set_tx_encoding('utf-8')

    def run(self):
        self._term.start()
        try:
            self._term.join()
        finally:
            self._term.close()
            print('')
