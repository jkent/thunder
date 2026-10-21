#!/usr/bin/env python3
# SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
# SPDX-License-Identifier: MIT

import asyncio
import os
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
USB_VREQ_CMD_NAND_RESCAN = 1
USB_VREQ_CMD_NAND_RAW_PAGE_WRITE = 2
USB_VREQ_CMD_NAND_RAW_PAGE_READ = 3
USB_VREQ_CMD_NAND_ERASE_BLOCK = 4
USB_VREQ_CMD_NAND_MARK_OKAY = 5

USB_VREQ_GETSET_CMDLINE = 0
USB_VREQ_GET_NAND_STATUS = 1
USB_VREQ_GET_NAND_INFO = 2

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
        self._usb_thread = asyncio.to_thread(self._usb_event_loop)
        asyncio.create_task(self._usb_thread)

    def close(self):
        self._stop_event.set()
        if self.handle:
            self.handle.releaseInterface(0)
            self.handle.close()
        self.context.close()

    def _usb_event_loop(self):
        while not self._stop_event.is_set():
            self.context.handleEventsTimeout(tv=0.1)

    def _callback(self, transfer):
        '''Called by the background thread when data arrives.'''
        status = transfer.getStatus()
        loop, future = transfer.getUserData()
        if status == usb1.TRANSFER_COMPLETED:
            length = transfer.getActualLength()
            data = transfer.getBuffer()
            loop.call_soon_threadsafe(future.set_result, (length, data))
        else:
            loop.call_soon_threadsafe(
                future.set_exception,
                RuntimeError(f'USB Transfer failed with status: {status}')
            )

    async def bulk_xfer(self, endpoint, data_or_length, zero=False, timeout=1000):
        loop = asyncio.get_running_loop()
        future = loop.create_future()
        transfer = self.handle.getTransfer()
        transfer.setBulk(endpoint, data_or_length, callback=self._callback, user_data=(loop, future), timeout=timeout)
        if zero:
            transfer.setAddZeroPacket(True)
        transfer.submit()
        try:
            return await future
        except asyncio.CancelledError:
            transfer.cancel()
            raise

    async def ctrl_xfer(self, bmRequestType, bRequest, wValue, wIndex, data_or_length, timeout=1000):
        loop = asyncio.get_running_loop()
        future = loop.create_future()
        transfer = self.handle.getTransfer()
        transfer.setControl(request_type=bmRequestType, request=bRequest, value=wValue, index=wIndex,
                            buffer_or_len=data_or_length, callback=self._callback, user_data=(loop, future),
                            timeout=timeout)
        transfer.submit()
        try:
            return await future
        except asyncio.CancelledError:
            transfer.cancel()
            raise

class ThunderUSB(USBDevice):
    def __init__(self):
        super().__init__(0x0403, 0x7BAD)

    async def cmd(self, req, index, data=b'', timeout=1000):
        await self.ctrl_xfer(usb1.ENDPOINT_OUT | usb1.REQUEST_TYPE_VENDOR | usb1.RECIPIENT_DEVICE,
                             USB_VREQ_CMD, req, index, data, timeout=timeout)

    async def data_in(self, req, index, data, length, timeout=1000):
        await self.ctrl_xfer(usb1.ENDPOINT_OUT | usb1.REQUEST_TYPE_VENDOR | usb1.RECIPIENT_DEVICE,
                             USB_VREQ_DATA, req, index, data, timeout=timeout)
        length, data = await self.bulk_xfer(USB_EP_IN, length, timeout=timeout)
        return bytes(data[:length])

    async def data_out(self, req, index, data, chunk, timeout=1000):
        await self.ctrl_xfer(usb1.ENDPOINT_OUT | usb1.REQUEST_TYPE_VENDOR | usb1.RECIPIENT_DEVICE,
                             USB_VREQ_DATA, req, index, data, timeout=timeout)
        await self.bulk_xfer(USB_EP_OUT, chunk, timeout=timeout)

    async def get(self, req, index, length, timeout=1000):
        length, data = await self.ctrl_xfer(usb1.ENDPOINT_IN | usb1.REQUEST_TYPE_VENDOR | usb1.RECIPIENT_DEVICE,
                                            USB_VREQ_GET, req, index, length, timeout=timeout)
        return bytes(data[:length])

    async def set(self, req, index, data, timeout=1000):
        await self.ctrl_xfer(usb1.ENDPOINT_OUT | usb1.REQUEST_TYPE_VENDOR | usb1.RECIPIENT_DEVICE,
                             USB_VREQ_SET, req, index, data, timeout=timeout)

    async def nand_status(self, chip_num):
        data = await self.get(USB_VREQ_GET_NAND_STATUS, chip_num, 2)
        return int.from_bytes(data, 'little', signed=True)

    async def nand_info(self, chip_num):
        struct = Struct('<QQII4xHHHBBB')
        class NandInfo(NamedTuple):
            id: int
            size: int
            blocks: int
            block_size: int
            pages_per_block: int
            page_size: int
            spare_size: int
            chip_num: int
            col_cycles: int
            row_cycles: int

            @classmethod
            def decode(cls, data):
                return cls(*struct.unpack(bytes(data)))

        data = await self.get(USB_VREQ_GET_NAND_INFO, chip_num, struct.size)
        return NandInfo.decode(data)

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

cmd_nand_info = Struct('<Iiiiii')
data_mem_info = Struct('<II')

@click.group(cls=RecursiveHelpGroup)
@click.pass_context
async def cli(ctx):
    thunder = ThunderUSB()
    ctx.obj = thunder
    ctx.call_on_close(thunder.close)

@cli.group('get')
async def cli_get():
    pass

@cli_get.command('cmdline')
@click.pass_context
async def cli_get_cmdline(ctx):
    thunder = ctx.obj

    cmdline = (await thunder.get(USB_VREQ_GETSET_CMDLINE, 0, 4096)).decode()
    print(cmdline)

@cli.group('mem')
async def cli_mem():
    pass

@cli_mem.command('dump')
@click.argument('filename')
@click.argument('length', type=int)
@click.argument('address', type=int, default=0)
@click.pass_context
async def cli_mem_dump(ctx, filename, length, address):
    thunder = ctx.obj

    data = await thunder.data_in(USB_VREQ_DATA_MEM_READ, 0, data_mem_info.pack(address, length), length)
    with open(filename, 'rb') as f:
        f.write(data[:length])

@cli_mem.command('load')
@click.argument('filename')
@click.argument('address', type=int, default=0)
@click.pass_context
async def cli_mem_load(ctx, filename, address):
    thunder = ctx.obj

    with open(filename, 'rb') as f:
        data = f.read()

    length = len(data)
    await thunder.data_out(USB_VREQ_DATA_MEM_WRITE, 0, data_mem_info.pack(address, length), data)

@cli.group('nand')
async def cli_nand():
    pass

@cli_nand.group('block')
async def cli_nand_block():
    pass

@cli_nand_block.command('erase')
@click.argument('block', type=int)
@click.option('-n', '--chip-num', type=int, default=0)
@click.pass_context
async def cli_nand_block_erase(ctx, block, chip_num):
    thunder = ctx.obj

    info = await thunder.nand_info(chip_num)
    if info.page_size == 0:
        print("Invalid NAND chip", file=stderr)
        exit(1)

    row = info.pages_per_block * block
    await thunder.cmd(USB_VREQ_CMD_NAND_ERASE_BLOCK, 0, cmd_nand_info.pack(0, chip_num, row, 0, 0, 0))
    status = await thunder.nand_status(chip_num)
    if status < 0 or status & 1:
        print(f'Error erasing block {block}!', file=stderr)

@cli_nand.group('chip')
async def cli_nand_chip():
    pass

@cli_nand_block.group('mark')
async def cli_nand_block_mark():
    pass

@cli_nand_block_mark.command('okay')
@click.argument('block', type=int)
@click.option('-n', '--chip-num', type=int, default=0)
@click.pass_context
async def cli_nand_block_mark_okay(ctx, block, chip_num):
    thunder = ctx.obj

    info = await thunder.nand_info(chip_num)
    if info.page_size == 0:
        print("Invalid NAND chip", file=stderr)
        exit(1)

    row = block * info.pages_per_block
    await thunder.cmd(USB_VREQ_CMD_NAND_MARK_OKAY, 0, cmd_nand_info.pack(0, chip_num, row, 0, 0, 0))

@cli_nand_chip.command('erase')
@click.option('-n', '--chip-num', type=int, default=0)
@click.option('--yes-i-am-sure', is_flag=True)
@click.pass_context
async def cli_nand_chip_erase(ctx, chip_num, yes_i_am_sure):
    thunder = ctx.obj

    if not yes_i_am_sure:
        print(f'Confirmation required to erase chip #{chip_num}!', file=stderr)
        return

    info = await thunder.nand_info(chip_num)
    if info.page_size == 0:
        print("Invalid NAND chip", file=stderr)
        exit(1)

    for block in range(info.blocks):
        row = info.pages_per_block * block
        await thunder.cmd(USB_VREQ_CMD_NAND_ERASE_BLOCK, 0, cmd_nand_info.pack(0, chip_num, row, 0, 0, 0))
        status = await thunder.nand_status(chip_num)
        if status < 0 or status & 1:
            print(f'Error erasing block {block}!', file=stderr)

@cli_nand.command('info')
@click.option('-n', '--chip-num', type=int, default=0)
@click.pass_context
async def cli_get_nand_info(ctx, chip_num):
    thunder = ctx.obj

    info = await thunder.nand_info(chip_num)
    id_string = info.id.to_bytes(8, 'little').hex(' ').upper()
    print(f'id              : {id_string}')
    print(f'size            : {info.size >> 20} MiB')
    print(f'blocks          : {info.blocks}')
    print(f'block_size      : {info.block_size >> 10} KiB')
    print(f'pages per block : {info.pages_per_block}')
    print(f'page size       : {info.page_size}')
    print(f'spare_size      : {info.spare_size}')

@cli_nand.group('raw')
async def cli_nand_raw():
    pass

@cli_nand_raw.command('dump')
@click.argument('filename')
@click.argument('first-page', type=int, default=0)
@click.argument('page-count', type=int, default=None)
@click.option('-n', '--chip-num', type=int, default=0)
@click.option('--no-oob', is_flag=True)
@click.pass_context
async def cli_nand_raw_dump(ctx, filename, first_page, page_count, chip_num, no_oob):
    thunder = ctx.obj

    info = await thunder.nand_info(chip_num)
    if info.page_size == 0:
        print("Invalid NAND chip", file=stderr)
        exit(1)

    if no_oob:
        row_size = info.page_size
    else:
        row_size = info.page_size + info.spare_size
    max_rows = (4 << 20) // row_size

    if page_count is None:
        page_count = info.blocks * info.pages_per_block - first_page

    with open(filename, 'wb') as f:
        row = first_page
        remaining_rows = page_count
        with Progress(page_count) as bar:
            while remaining_rows > 0:
                chunk_rows = min(remaining_rows, max_rows)
                await thunder.cmd(USB_VREQ_CMD_NAND_RAW_PAGE_READ, 0,
                              cmd_nand_info.pack(0, chip_num, row, 0, row_size, chunk_rows))
                length = chunk_rows * row_size
                chunk = await thunder.data_in(USB_VREQ_DATA_MEM_READ, 0, data_mem_info.pack(0, length), length,
                                              timeout=8000)
                assert(len(chunk) == length)

                row += chunk_rows
                remaining_rows -= chunk_rows
                f.write(chunk)
                bar.add(chunk_rows)

@cli_nand_raw.command('load')
@click.argument('filename')
@click.argument('first-page', type=int, default=0)
@click.option('-n', '--chip-num', type=int, default=0)
@click.option('--no-oob', is_flag=True)
@click.pass_context
async def cli_nand_raw_load(ctx, filename, first_page, chip_num, no_oob):
    thunder = ctx.obj

    info = await thunder.nand_info(chip_num)
    if info.page_size == 0:
        print("No such NAND chip", file=stderr)
        exit(1)

    if no_oob:
        row_size = info.page_size
    else:
        row_size = info.page_size + info.spare_size
    max_rows = (4 << 20) // row_size

    with open(filename, 'rb') as f:
        size = os.fstat(f.fileno()).st_size

        page_count = (size + row_size - 1) // row_size

        row = first_page
        remaining_rows = page_count
        with Progress(page_count) as bar:
            while remaining_rows > 0:
                chunk_rows = min(remaining_rows, max_rows)
                length = chunk_rows * row_size
                chunk = f.read(length).ljust(length, b'\xFF')
                await thunder.data_out(USB_VREQ_DATA_MEM_WRITE, 0,
                                       data_mem_info.pack(0, length), chunk, timeout=8000)
                await thunder.cmd(USB_VREQ_CMD_NAND_RAW_PAGE_WRITE, 0,
                              cmd_nand_info.pack(0, chip_num, row, 0, row_size, chunk_rows))
                status = await thunder.nand_status(chip_num)
                if status < 0 or status & 1:
                    print('Error writing!', file=stderr)
                    return

                row += chunk_rows
                remaining_rows -= chunk_rows
                bar.add(chunk_rows)

@cli_nand.command('rescan')
@click.option('-n', '--chip-num', type=int, default=0)
@click.pass_context
async def cli_nand_rescan(ctx, chip_num):
    thunder = ctx.obj

    await thunder.cmd(USB_VREQ_CMD_NAND_RESCAN, chip_num)

@cli.command('run')
@click.argument('address', type=int, default=0)
@click.pass_context
async def cli_run(ctx, address):
    thunder = ctx.obj

    await thunder.cmd(USB_VREQ_CMD_RUN, 0, struct.pack('<I', address))

@cli.group('set')
async def cli_set():
    pass

@cli_set.command('cmdline')
@click.argument('cmdline')
@click.pass_context
async def cli_set_cmdline(ctx, cmdline):
    thunder = ctx.obj

    data = cmdline.encode() + b'\0'
    await thunder.set(USB_VREQ_GETSET_CMDLINE, 0, data)

if __name__ == '__main__':
    cli()
