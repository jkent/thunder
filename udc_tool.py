#!/usr/bin/env python3
# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

import asyncio
import struct
import usb1
import sys


VID = 0x0403
PID = 0x7BAD

EP_OUT = 0x01
EP_IN  = 0x82

class AsyncUSBDevice:
    def __init__(self, vendor_id, product_id):
        self.context = usb1.USBContext()

        self.handle = self.context.openByVendorIDAndProductID(vendor_id, product_id)
        if not self.handle:
            raise RuntimeError("Device not found")
        self.handle.claimInterface(0)

        self._stop_event = asyncio.Event()
        self._usb_thread = asyncio.to_thread(self.usb_event_loop)
        asyncio.create_task(self._usb_thread)

    def usb_event_loop(self):
        while not self._stop_event.is_set():
            self.context.handleEventsTimeout(tv=0.1)

    async def bulk_xfer(self, endpoint, data_or_length, zero=False, timeout_ms=1000):
        loop = asyncio.get_running_loop()
        future = loop.create_future()
        transfer = self.handle.getTransfer()

        def callback(transfer_obj):
            '''Called by the background thread when data arrives.'''
            status = transfer_obj.getStatus()
            if status == usb1.TRANSFER_COMPLETED:
                length = transfer_obj.getActualLength()
                data = transfer_obj.getBuffer()
                loop.call_soon_threadsafe(future.set_result, (length, data))
            else:
                loop.call_soon_threadsafe(
                    future.set_exception,
                    RuntimeError(f'USB Transfer failed with status: {status}')
                )

        transfer.setBulk(endpoint, data_or_length, callback=callback, timeout=timeout_ms)
        if zero:
            transfer.setAddZeroPacket(True)
        transfer.submit()

        try:
            return await future
        except asyncio.CancelledError:
            transfer.cancel()
            raise

    async def ctrl_xfer(self, bmRequestType, bRequest, wValue, wIndex, data_or_length, timeout_ms=1000):
        loop = asyncio.get_running_loop()
        future = loop.create_future()
        transfer = self.handle.getTransfer()

        def callback(transfer_obj):
            '''Called by the background thread when data arrives.'''
            status = transfer_obj.getStatus()
            if status == usb1.TRANSFER_COMPLETED:
                length = transfer_obj.getActualLength()
                data = transfer_obj.getBuffer()
                loop.call_soon_threadsafe(future.set_result, (length, data))
            else:
                loop.call_soon_threadsafe(
                    future.set_exception,
                    RuntimeError(f'USB Transfer failed with status: {status}')
                )

        transfer.setControl(request_type=bmRequestType, request=bRequest, value=wValue, index=wIndex,
                            buffer_or_len=data_or_length, callback=callback, timeout=timeout_ms)
        transfer.submit()

        try:
            return await future
        except asyncio.CancelledError:
            transfer.cancel()
            raise

    async def close(self):
        self._stop_event.set()
        if self.handle:
            self.handle.releaseInterface(0)
            self.handle.close()
        self.context.close()

async def main():
    dev = AsyncUSBDevice(VID, PID)

    try:
        with open(sys.argv[1], 'rb') as f:
            data = f.read()

        bmRequestType = usb1.ENDPOINT_OUT | usb1.REQUEST_TYPE_VENDOR | usb1.RECIPIENT_DEVICE
        ctrl = struct.pack('<II', 0x00000000, len(data))
        await dev.ctrl_xfer(bmRequestType, 0x00, 0, 0, ctrl)

        await dev.bulk_xfer(EP_OUT, data)

        bmRequestType = usb1.ENDPOINT_OUT | usb1.REQUEST_TYPE_VENDOR | usb1.RECIPIENT_DEVICE
        ctrl = struct.pack('<II', 0x00000000, len(data))
        await dev.ctrl_xfer(bmRequestType, 0x01, 0, 0, ctrl)

        length, verify = await dev.bulk_xfer(EP_IN, len(data))

        bmRequestType = usb1.ENDPOINT_OUT | usb1.REQUEST_TYPE_VENDOR | usb1.RECIPIENT_DEVICE
        ctrl = struct.pack('<I', 0x00000000)
        await dev.ctrl_xfer(bmRequestType, 0x03, 0, 0, ctrl)

    finally:
        await dev.close()

if __name__ == '__main__':
    asyncio.run(main())
