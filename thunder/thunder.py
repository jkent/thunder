#!/usr/bin/env python3
# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT
from collections import namedtuple
from struct import Struct
from enum import IntEnum, auto
from threading import Lock

import usb1

USB_BULK_EP_OUT = 0x01
USB_BULK_EP_IN  = 0x82

class Req(IntEnum):
    LOOPBACK = 0
    MEM_INFO = auto()
    MEM_READ = auto()
    MEM_WRITE = auto()
    MEM_FILL = auto()
    EXEC = auto()
    POWER_OFF = auto()

class Status(IntEnum):
    ERROR_ILLMEMORY = -3
    ERROR_MALFORMED = auto()
    ERROR_UNDEF = auto()
    OK = auto()

req_hdr = Struct('<HH')
rsp_hdr = Struct('<Hh')

class ThunderError(RuntimeError):
    def __init__(self, status, message):
        self.status = status
        try:
            self.message = message.decode()
        except:
            self.message = 'Protocol error'
        super().__init__(self.message)

class Thunder:
    def __init__(self, vid=0x0403, pid=0x7BAD):
        self._vid = vid
        self._pid = pid
        self._lock = Lock()
        self._context = usb1.USBContext()
        self._handle = None

    def _connect(self):
        self._handle = self._context.openByVendorIDAndProductID(self._vid, self._pid)
        if self._handle is None:
            raise RuntimeError('Device not found or permission denied. See README.md')

        if self._handle.kernelDriverActive(0):
            self._handle.detachKernelDriver(0)

        self._handle.claimInterface(0)

    def close(self):
        if self._handle:
            self._handle.releaseInterface(0)
            self._handle.close()
        self._context.close()

    def usb_reset(self):
        if self._handle is None:
            self._connect()
        self._handle.resetDevice()

    def send_req(self, req_id, req=b'', no_rsp=False) -> bytearray | None:
        if self._handle is None:
            self._connect()

        try:
            with self._lock:
                data_out = req_hdr.pack(req_hdr.size, req_id) + req
                self._handle.bulkWrite(USB_BULK_EP_OUT, data_out)
                data_in = self._handle.bulkRead(USB_BULK_EP_IN, (1<<20) + (4<<10))
                if no_rsp:
                    return None
                hdr_len, status = rsp_hdr.unpack_from(data_in)
                if status != Status.OK:
                    raise ThunderError(status, data_in[hdr_len:])
                return data_in[hdr_len:]
        except usb1.USBErrorNoDevice:
            if self._handle:
                self._handle.close()
                self._handle = None
            return self.send_req(req_id, req, no_rsp)

    def loopback(self, data: bytearray | bytes=b''):
        return self.send_req(Req.LOOPBACK, data)

    def mem_info(self):
        rsp = self.send_req(Req.MEM_INFO)
        MemInfo = namedtuple('MemInfo', [
            'base', 'size', 'working_base', 'working_size'
        ])
        return MemInfo(*Struct('<IIII').unpack(rsp))

    def mem_read(self, address: int, length: int):
        req = Struct('<II').pack(address, length)
        return self.send_req(Req.MEM_READ, req)

    def mem_write(self, address: int, data: bytearray | bytes):
        req = Struct('<I').pack(address) + data
        self.send_req(Req.MEM_WRITE, req)

    def mem_fill(self, address: int, length: int, value: int=0x00):
        req = Struct('<IIB').pack(address, length, value)
        self.send_req(Req.MEM_FILL, req)

    def exec(self, address: int, cmdline: str | None=None):
        if cmdline is None:
            cmdline = ''
        cmdline = cmdline.encode()
        req = Struct('<IH').pack(address, len(cmdline)) + cmdline
        self.send_req(Req.EXEC, req)

    def power_off(self):
        self.send_req(Req.POWER_OFF)
