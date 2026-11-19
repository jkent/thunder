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
    LOOPBACK                = 0
    REG_READ                = auto()
    REG_WRITE               = auto()
    MEM_INFO                = auto()
    MEM_READ                = auto()
    MEM_WRITE               = auto()
    MEM_FILL                = auto()
    EXEC                    = auto()
    POWER_OFF               = auto()
    NAND_INFO               = auto()
    NAND_SCAN               = auto()
    NAND_MARK_BLOCK_GOOD    = auto()
    NAND_ERASE_BLOCK        = auto()
    NAND_READ_PAGE          = auto()
    NAND_WRITE_PAGE         = auto()

class Status(IntEnum):
    ERROR_OOM           = -5
    ERROR_ILLMEMORY     = auto()
    ERROR_PARAM         = auto()
    ERROR_MALFORMED     = auto()
    ERROR_UNDEF         = auto()
    OK                  = auto()

req_hdr = Struct('<HHI')
rsp_hdr = Struct('<hHI')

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

    def reset(self):
        if self._handle is None:
            self._connect()
        self._handle.resetDevice()

    def send_req(self, req_id, req=b'', req_data=b'', no_rsp=False) -> bytearray | bytes:
        if self._handle is None:
            self._connect()

        try:
            with self._lock:
                raw_req = req_hdr.pack(req_id, len(req), len(req_data)) + req
                try:
                    self._handle.bulkWrite(USB_BULK_EP_OUT, raw_req)
                    if req_data:
                        self._handle.bulkWrite(USB_BULK_EP_OUT, req_data)
                except usb1.USBErrorPipe:
                    pass
                if no_rsp:
                    return b'', b''
                raw_rsp = self._handle.bulkRead(USB_BULK_EP_IN, 512)
                status, rsp_len, data_len = rsp_hdr.unpack_from(raw_rsp)
                rsp = raw_rsp[rsp_hdr.size:rsp_hdr.size + rsp_len]
                if status != Status.OK:
                    raise ThunderError(status, rsp)
                rsp_data = b'' if data_len == 0 else self._handle.bulkRead(USB_BULK_EP_IN, (data_len + 1) & ~1)
                rsp_data = rsp_data[:data_len]
                return rsp, rsp_data
        except usb1.USBErrorNoDevice:
            if self._handle:
                self._handle.close()
                self._handle = None
            return self.send_req(req_id, req, req_data, no_rsp)

    def loopback(self, data: bytearray | bytes):
        rsp, rsp_data = self.send_req(Req.LOOPBACK, req_data=data)
        return rsp_data

    def reg_read(self, width, address):
        req = Struct('<IB').pack(address, width)
        rsp, _ = self.send_req(Req.REG_READ, req)
        return Struct('<Q').unpack(rsp)[0]

    def reg_write(self, width, address, value):
        req = Struct('<IB3xQ').pack(address, width, value)
        self.send_req(Req.REG_WRITE, req)

    def mem_info(self):
        rsp, rsp_data = self.send_req(Req.MEM_INFO)
        MemInfo = namedtuple('MemInfo', [
            'base', 'size', 'working_base', 'working_size'
        ])
        return MemInfo(*Struct('<IIII').unpack(rsp))

    def mem_read(self, address: int, length: int):
        req = Struct('<II').pack(address, length)
        rsp, rsp_data = self.send_req(Req.MEM_READ, req)
        return rsp_data

    def mem_write(self, address: int, data: bytearray | bytes):
        req = Struct('<II').pack(address, len(data))
        self.send_req(Req.MEM_WRITE, req, data)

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
        self.send_req(Req.POWER_OFF, no_rsp=True)

    def nand_info(self, chip_num=0):
        req = Struct('<B').pack(chip_num)
        rsp, rsp_data = self.send_req(Req.NAND_INFO, req)
        NandInfo = namedtuple('NandInfo', [
            'chip_id', 'size', 'raw_size', 'block_size', 'raw_block_size',
            'page_size', 'raw_page_size', 'spare_size', 'bad_blocks'
        ])
        bad_block_bitmap = rsp_data
        bad_blocks = []
        for i, byte in enumerate(bad_block_bitmap):
            for bit in range(8):
                if byte & (1 << bit):
                    bad_blocks.append(i * 8 + bit)
        return NandInfo(*Struct('<QQQIIHHH').unpack(rsp) + (bad_blocks,))

    def nand_scan(self, chip_num=0):
        req = Struct('<B').pack(chip_num)
        rsp, rsp_data = self.send_req(Req.NAND_SCAN, req)
        return Struct('<?').unpack(rsp)[0]

    def nand_mark_good(self, block_num, chip_num=0):
        req = Struct('<IB').pack(block_num, chip_num)
        self.send_req(Req.NAND_MARK_BLOCK_GOOD, req)

    def nand_erase_block(self, block, chip_num=0):
        req = Struct('<HB').pack(block, chip_num)
        self.send_req(Req.NAND_ERASE_BLOCK, req)

    def nand_read_page(self, page, chip_num=0, raw=False):
        req = Struct('<IB?').pack(page, chip_num, raw)
        rsp, rsp_data = self.send_req(Req.NAND_READ_PAGE, req)
        return rsp_data

    def nand_write_page(self, page, data, chip_num=0, raw=False):
        req = Struct('<IB?').pack(page, chip_num, raw)
        self.send_req(Req.NAND_WRITE_PAGE, req, data)
