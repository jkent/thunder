#!/usr/bin/env python3
# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

import asyncio
import struct
from struct import Struct
from sys import stderr
from typing import NamedTuple

import asyncclick as click
import usb1

USB_EP_OUT = 0x01
USB_EP_IN  = 0x82

USB_VREQ_DATA = 0
USB_VREQ_CMD = 1
USB_VREQ_GET = 2
USB_VREQ_SET = 3

USB_VREQ_DATA_MEM_WRITE = 0
USB_VREQ_DATA_MEM_READ = 1

USB_VREQ_CMD_RUN = 0
USB_VREQ_CMD_NAND_RAW_PAGE_WRITE = 1
USB_VREQ_CMD_NAND_RAW_PAGE_READ = 2

USB_VREQ_GETSET_CMDLINE = 0
USB_VREQ_GET_NANDID = 1
USB_VREQ_GET_NANDINFO = 2

class Progress:
    def __init__(self, total):
        self._total =  total or 1
        self._value = 0
    def __enter__(self):
        return self
    def __exit__(self, exc_type, exc_val, exc_tb):
        if exc_type is None:
            self._value = self._total
            self.update()
        if self._value > 0:
            print(file=stderr)
        return False
    def update(self):
        percent = int((self._value / self._total) * 100)
        bar = '#' * (percent // 2) + '-' * (50 - (percent // 2))
        stderr.write(f'\r[{bar}] {percent: 3d}%')
        stderr.flush()
    def add(self, increment):
        self._value += increment
        self.update()

class USBDevice:
    def __init__(self, vendor_id, product_id):
        self.context = usb1.USBContext()

        self.handle = self.context.openByVendorIDAndProductID(vendor_id, product_id)
        if not self.handle:
            raise RuntimeError("Device not found")
        self.handle.claimInterface(0)

        self._stop_event = asyncio.Event()
        self._usb_thread = asyncio.to_thread(self.usb_event_loop)
        asyncio.create_task(self._usb_thread)

    def close(self):
        self._stop_event.set()
        if self.handle:
            self.handle.releaseInterface(0)
            self.handle.close()
        self.context.close()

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


class RecursiveHelpGroup(click.Group):
    def format_help(self, ctx, formatter):
        # 1. Render the standard help documentation for the current group
        #super().format_help(ctx, formatter)
        self.format_usage(ctx, formatter)
        self.format_help_text(ctx, formatter)
        click.Command.format_options(self, ctx, formatter)
        commands = self._get_commands(ctx, formatter)

        if len(commands):
            limit = formatter.width - 6 - max(len(cmd[0]) for cmd in commands)

            rows = []
            for path, cmd in commands:
                help = cmd.get_short_help_str(limit)
                rows.append((path, help))

            if rows:
                with formatter.section("Commands"):
                    formatter.write_dl(rows)

    def _get_commands(self, ctx, formatter, prefix=""):
        commands = []
        for cmd_name in self.list_commands(ctx):
            cmd = self.get_command(ctx, cmd_name)
            if cmd is None or cmd.hidden:
                continue
            path = f"{prefix} {cmd_name}" if prefix else cmd_name
            if isinstance(cmd, click.Group):
                commands.extend(RecursiveHelpGroup._get_commands(cmd, ctx, formatter, prefix=path))
                continue
            commands.append((path, cmd))
        return commands

async def get_nand_info(dev, bank):
    struct = Struct('<QQII4xHHHBBB')

    class NandInfo(NamedTuple):
        id: int
        size: int
        blocks: int
        block_size: int
        pages_per_block: int
        page_size: int
        spare_size: int
        bank: int
        col_cycles: int
        row_cycles: int

        @classmethod
        def decode(cls, data):
            return cls(*struct.unpack(bytes(data)))

    _, data = await dev.ctrl_xfer(usb1.ENDPOINT_IN | usb1.REQUEST_TYPE_VENDOR | usb1.RECIPIENT_DEVICE,
                                  USB_VREQ_GET, USB_VREQ_GET_NANDINFO, bank, struct.size)
    return NandInfo.decode(bytes(data))

@click.group(cls=RecursiveHelpGroup)
@click.pass_context
async def cli(ctx):
    dev = USBDevice(0x0403, 0x7BAD)
    ctx.obj = dev
    ctx.call_on_close(dev.close)

@cli.group('dump')
async def cli_dump():
    pass

@cli_dump.command('mem')
@click.argument('filename')
@click.argument('length', type=int)
@click.argument('address', type=int, default=0)
@click.pass_context
async def cli_dump_mem(ctx, filename, length, address):
    dev = ctx.obj

    await dev.ctrl_xfer(usb1.ENDPOINT_OUT | usb1.REQUEST_TYPE_VENDOR | usb1.RECIPIENT_DEVICE,
                        USB_VREQ_DATA, USB_VREQ_DATA_MEM_READ, 0,
                        struct.pack('<II', address, length))
    length, data = await dev.bulk_xfer(USB_EP_IN, length)
    with open(filename, 'rb') as f:
        f.write(data[:length])

@cli_dump.command('raw-nand')
@click.argument('filename')
@click.argument('first-page', type=int, default=0)
@click.argument('count', type=int, default=None)
@click.option('-b', '--bank', type=int, default=0)
@click.pass_context
async def cli_dump_raw_nand(ctx, filename, first_page, count, bank):
    dev = ctx.obj

    info = await get_nand_info(dev, bank)
    raw_page_size = info.page_size + info.spare_size
    if count is None:
        count = info.blocks * info.pages_per_block - first_page
    max_pages_per_read = (4 << 20) // raw_page_size

    with open(filename, 'wb') as f:
        chunk_page = first_page
        remaining_pages = count
        with Progress(remaining_pages) as bar:
            while remaining_pages > 0:
                pages_to_read = min(remaining_pages, max_pages_per_read)
                await dev.ctrl_xfer(usb1.ENDPOINT_OUT | usb1.REQUEST_TYPE_VENDOR | usb1.RECIPIENT_DEVICE,
                                    USB_VREQ_CMD, USB_VREQ_CMD_NAND_RAW_PAGE_READ, 0,
                                    struct.pack('<Iiii', 0, bank, chunk_page, pages_to_read))
                await asyncio.sleep(0.1)
                length = pages_to_read * raw_page_size
                await dev.ctrl_xfer(usb1.ENDPOINT_OUT | usb1.REQUEST_TYPE_VENDOR | usb1.RECIPIENT_DEVICE,
                                    USB_VREQ_DATA, USB_VREQ_DATA_MEM_READ, 0,
                                    struct.pack('<II', 0, length), timeout_ms=8000)
                chunk_length, chunk = await dev.bulk_xfer(USB_EP_IN, length, timeout_ms=8000)
                assert(chunk_length == length)

                chunk_page += pages_to_read
                remaining_pages -= pages_to_read
                f.write(chunk[:length])
                bar.add(pages_to_read)


@cli.group('get')
async def cli_get():
    pass

@cli_get.command('cmdline')
@click.pass_context
async def cli_get_cmdline(ctx):
    dev = ctx.obj

    length, data = await dev.ctrl_xfer(usb1.ENDPOINT_IN | usb1.REQUEST_TYPE_VENDOR | usb1.RECIPIENT_DEVICE,
                                       USB_VREQ_GET, USB_VREQ_GETSET_CMDLINE, 0, 4096)
    cmdline = bytes(data[:length]).decode()
    print(cmdline)

@cli_get.command('nand-info')
@click.argument('bank', default=0)
@click.pass_context
async def cli_get_nand_info(ctx, bank):
    dev = ctx.obj

    info = await get_nand_info(dev, bank)
    print(info)

@cli.group('erase')
async def cli_erase():
    pass

@cli.group('load')
async def cli_load():
    pass

@cli_load.command('mem')
@click.argument('filename')
@click.argument('address', type=int, default=0)
@click.pass_context
async def cli_load_mem(ctx, filename, address):
    dev = ctx.obj

    with open(filename, 'rb') as f:
        data = f.read()

    length = len(data)
    await dev.ctrl_xfer(usb1.ENDPOINT_OUT | usb1.REQUEST_TYPE_VENDOR | usb1.RECIPIENT_DEVICE,
                        USB_VREQ_DATA, USB_VREQ_DATA_MEM_WRITE, 0,
                        struct.pack('<II', address, length))
    await dev.bulk_xfer(USB_EP_OUT, data)

@cli.command('run')
@click.argument('address', type=int, default=0)
@click.pass_context
async def cli_run(ctx, address):
    dev = ctx.obj

    await dev.ctrl_xfer(usb1.ENDPOINT_OUT | usb1.REQUEST_TYPE_VENDOR | usb1.RECIPIENT_DEVICE,
                        USB_VREQ_CMD, USB_VREQ_CMD_RUN, 0,
                        struct.pack('<I', address))

@cli.group('set')
async def cli_set():
    pass

@cli_set.command('cmdline')
@click.argument('cmdline')
@click.pass_context
async def cli_set_cmdline(ctx, cmdline):
    dev = ctx.obj

    data = cmdline.encode() + b'\0'
    await dev.ctrl_xfer(usb1.ENDPOINT_OUT | usb1.REQUEST_TYPE_VENDOR | usb1.RECIPIENT_DEVICE,
                        USB_VREQ_SET, USB_VREQ_GETSET_CMDLINE, 0, data)


if __name__ == '__main__':
    cli()
