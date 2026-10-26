# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

from serial.tools.miniterm import Miniterm


class Terminal:
    def __init__(self, sp, baudrate=115200):
        self.sp = sp

    def run(self):
        term = Miniterm(
            self.sp,
            echo=False,
            eol='crlf',
            filters=['direct']
        )
        term.set_rx_encoding('utf-8')
        term.set_tx_encoding('utf-8')
        term.start()

        try:
            term.join(True)
        finally:
            term.close()
            print('')
