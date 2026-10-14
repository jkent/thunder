#!/usr/bin/env python3
# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

import asyncclick as click
import asyncio
import struct
import usb1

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

class UdcTool:
    def __init__(self):
        self.dev = AsyncUSBDevice(0x0403, 0x7BAD)

    async def memory_load(self, data, address=0x00000000):
        bmRequestType = usb1.ENDPOINT_OUT | usb1.REQUEST_TYPE_VENDOR | usb1.RECIPIENT_DEVICE
        await self.dev.ctrl_xfer(bmRequestType, 0x00, 0, 0,
                                 struct.pack('<II', address, len(data)))
        await self.dev.bulk_xfer(0x01, data)

    async def memory_dump(self, length, address=0x00000000):
        bmRequestType = usb1.ENDPOINT_OUT | usb1.REQUEST_TYPE_VENDOR | usb1.RECIPIENT_DEVICE
        await self.dev.ctrl_xfer(bmRequestType, 0x01, 0, 0,
                                 struct.pack('<II', address, length))
        _, data = await self.dev.bulk_xfer(0x82, length)
        return data

    async def set_cmdline(self, cmdline):
        bmRequestType = usb1.ENDPOINT_OUT | usb1.REQUEST_TYPE_VENDOR | usb1.RECIPIENT_DEVICE
        await self.dev.ctrl_xfer(bmRequestType, 0x02, 0, 0, cmdline.encode())

    async def jump(self, address=0x00000000):
        bmRequestType = usb1.ENDPOINT_OUT | usb1.REQUEST_TYPE_VENDOR | usb1.RECIPIENT_DEVICE
        await self.dev.ctrl_xfer(bmRequestType, 0x03, 0, 0,
                                 struct.pack('<I', address))

    async def close(self):
        await self.dev.close()

@click.command()
@click.option('-l', '--load', nargs=2, type=(int, str), metavar='ADDRESS PATH')
@click.option('-d', '--dump', nargs=3, type=(int, int, str), metavar='ADDRESS LENGTH PATH')
@click.option('-c', '--cmdline', type=str, metavar='CMDLINE')
@click.option('-x', '--execute', type=int, metavar='ADDRESS')
async def main(load, dump, cmdline, execute):
    udc_tool = UdcTool()
    try:
        if load is not None:
            address, path = load
            with open(path, 'rb') as f:
                data = f.read()
                await udc_tool.memory_load(data, address)

        if dump is not None:
            address, length, path = dump
            with open(path, 'wb') as f:
                data = await udc_tool.memory_dump(length, address)
                f.write(data)

        if cmdline is not None:
            await udc_tool.set_cmdline(cmdline)

        if execute is not None:
            address = execute
            await udc_tool.jump(address)

    finally:
        await udc_tool.close()

if __name__ == '__main__':
    main()
