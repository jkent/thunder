#!/bin/sh
# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

if [ ! -d venv ]; then
    python -m venv venv
    ./venv/bin/pip install cmd2 libusb1 pyserial
fi
. ./venv/bin/activate

python3 thunder.py
