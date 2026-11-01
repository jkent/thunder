/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <arm/irq.h>

#include "arm/cache.h"
#include "arm/mmu.h"
#include "driver/power.h"
#include "driver/nand.h"
#include "entry.h"
#include "lib/atags.h"
#include "lib/macros.h"
#include "thunder.h"
#include "../../subprojects/mach/include/driver/nand.h"


#define MACH_LF1000 0x7EC

enum {
    REQ_LOOPBACK,
    REQ_MEM_INFO,
    REQ_MEM_READ,
    REQ_MEM_WRITE,
    REQ_MEM_FILL,
    REQ_EXEC,
    REQ_POWER_OFF,
    REQ_NAND_INFO,
    REQ_NAND_SCAN,
    REQ_NAND_MARK_BLOCK_GOOD,
    REQ_NAND_ERASE_BLOCK,
    REQ_NAND_READ_PAGE,
    REQ_NAND_WRITE_PAGE,
};

static void req_loopback(const void *buf, size_t len)
{
    thunder_send_rsp(THUNDER_STATUS_OK, buf, len);
}

static bool mem_is_readable(uintptr_t address, size_t size)
{
    uintptr_t mem_base = entry_info.memory_base;
    size_t mem_end = mem_base + entry_info.memory_size;
    return address >= mem_base && address + size <= mem_end;
}

static bool mem_is_writable(uintptr_t address, size_t size)
{
    uintptr_t mem_base = entry_info.memory_base;
    size_t mem_end = mem_base + entry_info.memory_size - entry_info.working_size;
    return address >= mem_base && address + size <= mem_end;
}

static bool mem_is_executable(uintptr_t address)
{
    uintptr_t mem_base = entry_info.memory_base;
    size_t mem_end = mem_base + entry_info.memory_size - entry_info.working_size;
    return address >= mem_base && address < mem_end;
}

static void req_mem_info(const void *buf, size_t len)
{
    if (len != 0) {
        thunder_send_err(THUNDER_STATUS_ERROR_MALFORMED, "malformed request");
        return;
    }

    struct rsp {
        uintptr_t base;
        size_t size;
        uintptr_t working_base;
        size_t working_size;
    } __packed rsp = {
        .base = entry_info.memory_base,
        .size = entry_info.memory_size,
        .working_base = entry_info.working_base,
        .working_size = entry_info.working_size,
    };

    thunder_send_rsp(THUNDER_STATUS_OK, &rsp, sizeof(rsp));
}

static void req_mem_read(const void *buf, size_t len)
{
    const struct req {
        uintptr_t address;
        size_t size;
    } __packed *req = buf;

    if (len != sizeof(*req) || req->size > SZ_1M) {
        thunder_send_err(THUNDER_STATUS_ERROR_MALFORMED, "malformed request");
        return;
    }

    if (!mem_is_readable(req->address, req->size)) {
        thunder_send_err(THUNDER_STATUS_ERROR_ILLMEM, "illegal memory access");
        return;
    }

    thunder_send_rsp(THUNDER_STATUS_OK, (void *) req->address, req->size);
}

static void req_mem_write(const void *buf, size_t len)
{
    const struct req {
        uintptr_t address;
        uint8_t data[];
    } __packed *req = buf;

    if (len < sizeof(*req) || len - sizeof(*req) > SZ_1M) {
        thunder_send_err(THUNDER_STATUS_ERROR_MALFORMED, "malformed request");
        return;
    }

    if (!mem_is_writable(req->address, len - sizeof(*req))) {
        thunder_send_err(THUNDER_STATUS_ERROR_ILLMEM, "illegal memory access");
        return;
    }

    memcpy((void *) req->address, req->data, len - sizeof(*req));
    thunder_send_rsp(THUNDER_STATUS_OK, NULL, 0);
}

static void req_mem_fill(const void *buf, size_t len)
{
    const struct req {
        uintptr_t address;
        size_t size;
        uint8_t value;
    } __packed *req = buf;

    if (len != sizeof(*req)) {
        thunder_send_err(THUNDER_STATUS_ERROR_MALFORMED, "malformed request");
        return;
    }

    if (!mem_is_writable(req->address, req->size)) {
        thunder_send_err(THUNDER_STATUS_ERROR_ILLMEM, "illegal memory access");
        return;
    }

    memset((void *) req->address, req->value, req->size);
    thunder_send_rsp(THUNDER_STATUS_OK, NULL, 0);
}

static void req_exec(const void *buf, size_t len)
{
    const struct req {
        uintptr_t address;
        uint16_t cmdline_len;
        uint8_t cmdline[];
    } __packed *req = buf;

    if (len < sizeof(*req) || len != sizeof(*req) + req->cmdline_len) {
        thunder_send_err(THUNDER_STATUS_ERROR_MALFORMED, "malformed request");
        return;
    }

    if (!mem_is_executable(req->address)) {
        thunder_send_err(THUNDER_STATUS_ERROR_ILLMEM, "illegal memory access");
        return;
    }

    const void *atags = build_atags((const char *) req->cmdline, req->cmdline_len);
    if (!atags) {
        thunder_send_err(THUNDER_STATUS_ERROR_OOM, "out of memory");
        return;
    }

    thunder_send_rsp(THUNDER_STATUS_OK, NULL, 0);

    disable_irqs();
    irq_init();
    mmu_disable();
    icache_disable();

    typedef void (*entrypoint_t)(uint32_t r0, uint32_t mach_id, const void *atags);
    entrypoint_t entrypoint = (void *) req->address;
    entrypoint(0, MACH_LF1000, NULL);

    while (true) {
        power_off();
    }
}

static void req_power_off(const void *buf, size_t len)
{
    (void) buf;

     if (len != 0) {
         thunder_send_err(THUNDER_STATUS_ERROR_MALFORMED, "malformed request");
         return;
     }

    thunder_send_rsp(THUNDER_STATUS_OK, NULL, 0);

    power_off();
}

static void req_nand_info(const void *buf, size_t len)
{
    const struct req {
        uint8_t chip_num;
    } __packed *req = buf;

    if (len != sizeof(*req)) {
        thunder_send_err(THUNDER_STATUS_ERROR_MALFORMED, "malformed request");
        return;
    }

    if (req->chip_num > 1) {
        thunder_send_err(THUNDER_STATUS_ERROR_PARAM, "chip_num out of range");
        return;
    }

    struct rsp {
        uint64_t chip_id;
        uint64_t size;
        uint64_t raw_size;
        uint32_t block_size;
        uint32_t raw_block_size;
        uint16_t page_size;
        uint16_t raw_page_size;
        uint16_t spare_size;
        uint8_t bad_blocks[];
    } __packed *rsp;

    nand_chip_t *nand = &nand_chip[req->chip_num];
    size_t num_blocks = 0;
    if (nand->info != NULL) {
        num_blocks = nand->info->size / nand->info->block_size;
    }
    size_t rsp_len = sizeof(*rsp) + num_blocks / 8;
    rsp = calloc(1, rsp_len);

    rsp->chip_id = nand->chip_id;
    if (nand->info != NULL) {
        rsp->size = nand->info->size;
        rsp->raw_size = nand->raw_size;
        rsp->block_size = nand->info->block_size;
        rsp->raw_block_size = nand->raw_block_size;
        rsp->page_size = nand->info->page_size;
        rsp->raw_page_size = nand->raw_page_size;
        rsp->spare_size = nand->info->spare_size;
        memcpy(rsp->bad_blocks, nand->bad_blocks, num_blocks / 8);
    }

    thunder_send_rsp(THUNDER_STATUS_OK, rsp, rsp_len);
}

static void req_nand_scan(const void *buf, size_t len)
{
    const struct req {
        uint8_t chip_num;
    } __packed *req = buf;

    if (len != sizeof(*req)) {
        thunder_send_err(THUNDER_STATUS_ERROR_MALFORMED, "malformed request");
        return;
    }

    if (req->chip_num > 1) {
        thunder_send_err(THUNDER_STATUS_ERROR_PARAM, "chip_num out of range");
        return;
    }

    struct rsp {
        bool detected;
    } __packed rsp;

    rsp.detected = nand_scan(req->chip_num);

    thunder_send_rsp(THUNDER_STATUS_OK, &rsp, sizeof(rsp));
}

static void req_nand_mark_block_good(const void *buf, size_t len)
{
    const struct req {
        uint32_t block_num;
        uint8_t chip_num;
    } __packed *req = buf;

    if (len != sizeof(*req)) {
        thunder_send_err(THUNDER_STATUS_ERROR_MALFORMED, "malformed request");
        return;
    }

    if (req->chip_num > 1) {
        thunder_send_err(THUNDER_STATUS_ERROR_PARAM, "chip_num out of range");
        return;
    }

    nand_chip_t *nand = &nand_chip[req->chip_num];
    if (!nand->info) {
        thunder_send_err(THUNDER_STATUS_ERROR_NAND, "NAND not present");
        return;
    }

    size_t num_blocks = nand->info->size / nand->info->block_size;
    if (req->block_num >= num_blocks) {
        thunder_send_err(THUNDER_STATUS_ERROR_PARAM, "block_num out of range");
        return;
    }

    nand->bad_blocks[req->block_num / 8] &= ~BIT(req->block_num % 8);

    thunder_send_rsp(THUNDER_STATUS_OK, NULL, 0);
}

static void req_nand_erase_block(const void *buf, size_t len)
{
    const struct req {
        uint16_t block;
        uint8_t chip_num;
    } __packed *req = buf;

    if (len != sizeof(*req)) {
        thunder_send_err(THUNDER_STATUS_ERROR_MALFORMED, "malformed request");
        return;
    }

    if (req->chip_num > 1) {
        thunder_send_err(THUNDER_STATUS_ERROR_PARAM, "chip_num out of range");
        return;
    }

    nand_chip_t *nand = &nand_chip[req->chip_num];
    if (!nand->info) {
        thunder_send_err(THUNDER_STATUS_ERROR_NAND, "NAND not present");
        return;
    }

    if (req->block >= nand->total_blocks) {
        thunder_send_err(THUNDER_STATUS_ERROR_PARAM, "blocks is out of range");
        return;
    }

    bool success = false;
    if (nand_acquire(req->chip_num, MS_TO_KTICK(1000))) {
        success = nand_erase_block(req->block * nand->pages_per_block);
    }

    if (success) {
        thunder_send_rsp(THUNDER_STATUS_OK, NULL, 0);
    } else {
        thunder_send_err(THUNDER_STATUS_ERROR_NAND, "nand erase failed");
    }
}

static void req_nand_read_page(const void *buf, size_t len)
{
    const struct req {
        uint32_t page;
        uint8_t chip_num;
        bool raw;
    } __packed *req = buf;

    if (len != sizeof(*req)) {
        thunder_send_err(THUNDER_STATUS_ERROR_MALFORMED, "malformed request");
        return;
    }

    if (req->chip_num > 1) {
        thunder_send_err(THUNDER_STATUS_ERROR_PARAM, "chip_num out of range");
        return;
    }

    nand_chip_t *nand = &nand_chip[req->chip_num];
    if (!nand->info) {
        thunder_send_err(THUNDER_STATUS_ERROR_NAND, "NAND not present");
        return;
    }

    if (req->page > nand->total_pages) {
        thunder_send_err(THUNDER_STATUS_ERROR_PARAM, "page is out of range");
        return;
    }

    void *data = malloc(nand->raw_page_size);
    bool status = false;
    size_t size;
    if (req->raw) {
        size = nand->raw_page_size;
        if (nand_acquire(req->chip_num, MS_TO_KTICK(1000))) {
            status = nand_read_page_raw(req->page, data);
            nand_release();
        }
    } else {
        size = nand->info->page_size;
        if (nand_acquire(req->chip_num, MS_TO_KTICK(1000))) {
            status = nand_read_page(req->page, data);
            nand_release();
        }
    }
    if (status) {
        thunder_send_rsp(THUNDER_STATUS_OK, data, size);
    } else {
        thunder_send_err(THUNDER_STATUS_ERROR_NAND, "error reading NAND page");
    }
    free(data);
}

static void req_nand_write_page(const void *buf, size_t len)
{
    const struct req {
        uint32_t page;
        uint8_t chip_num;
        bool raw;
        uint16_t padding;
        uint8_t data[];
    } __packed *req = buf;

    if (len < sizeof(*req)) {
        thunder_send_err(THUNDER_STATUS_ERROR_MALFORMED, "malformed request");
        return;
    }

    if (req->chip_num > 1) {
        thunder_send_err(THUNDER_STATUS_ERROR_PARAM, "chip_num out of range");
        return;
    }

    nand_chip_t *nand = &nand_chip[req->chip_num];
    if (!nand->info) {
        thunder_send_err(THUNDER_STATUS_ERROR_NAND, "NAND not present");
        return;
    }

    if (req->raw && len - sizeof(*req) != nand->raw_page_size) {
        thunder_send_err(THUNDER_STATUS_ERROR_MALFORMED, "malformed request");
        return;
    }

    if (!req->raw && len - sizeof(*req) != nand->info->page_size) {
        thunder_send_err(THUNDER_STATUS_ERROR_MALFORMED, "malformed request");
        return;
    }

    bool status = false;
    if (nand_acquire(req->chip_num, MS_TO_KTICK(1000))) {
        if (req->raw) {
            status = nand_write_page_raw(req->page, req->data);
        } else {
            status = nand_write_page(req->page, req->data);
        }
        nand_release();
    }
    if (status) {
        thunder_send_rsp(THUNDER_STATUS_OK, NULL, 0);
    } else {
        thunder_send_err(THUNDER_STATUS_ERROR_NAND, "error writing NAND page");
    }
}

typedef void (*req_handler_t)(const void *buf, size_t len);
static req_handler_t req_handlers[] = {
    [REQ_LOOPBACK]              = req_loopback,
    [REQ_MEM_INFO]              = req_mem_info,
    [REQ_MEM_READ]              = req_mem_read,
    [REQ_MEM_WRITE]             = req_mem_write,
    [REQ_MEM_FILL]              = req_mem_fill,
    [REQ_EXEC]                  = req_exec,
    [REQ_POWER_OFF]             = req_power_off,
    [REQ_NAND_INFO]             = req_nand_info,
    [REQ_NAND_SCAN]             = req_nand_scan,
    [REQ_NAND_MARK_BLOCK_GOOD]  = req_nand_mark_block_good,
    [REQ_NAND_ERASE_BLOCK]      = req_nand_erase_block,
    [REQ_NAND_READ_PAGE]        = req_nand_read_page,
    [REQ_NAND_WRITE_PAGE]       = req_nand_write_page,
};

void thunder_req_handler(uint16_t index, const void *buf, size_t len)
{
    if (index >= COUNTOF(req_handlers)) {
        thunder_send_err(THUNDER_STATUS_ERROR_UNDEF, "undefined request");
        return;
    }
    req_handlers[index](buf, len);
}
