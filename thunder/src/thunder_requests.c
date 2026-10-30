/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <arm/irq.h>

#include "arm/cache.h"
#include "arm/mmu.h"
#include "driver/power.h"
#include "entry.h"
#include "lib/macros.h"
#include "thunder.h"
#include "lib/atags.h"


#define MACH_LF1000 0x7EC

enum {
    REQ_LOOPBACK,
    REQ_MEM_INFO,
    REQ_MEM_READ,
    REQ_MEM_WRITE,
    REQ_MEM_FILL,
    REQ_EXEC,
    REQ_POWER_OFF,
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
    struct req {
        uintptr_t address;
        size_t size;
    } __packed;

    const struct req *req = buf;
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
    struct req {
        uintptr_t address;
        uint8_t data[];
    } __packed;

    const struct req *req = buf;
    if (len < sizeof(*req) || len > sizeof(*req) + SZ_1M) {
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
    struct req {
        uintptr_t address;
        size_t size;
        uint8_t value;
    } __packed;

    const struct req *req = buf;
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
    struct req {
        uintptr_t address;
        uint16_t cmdline_len;
        uint8_t cmdline[];
    } __packed;

    const struct req *req = buf;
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
     if (len != 0) {
         thunder_send_err(THUNDER_STATUS_ERROR_MALFORMED, "malformed request");
         return;
     }

    thunder_send_rsp(THUNDER_STATUS_OK, NULL, 0);

    power_off();
}

typedef void (*req_handler_t)(const void *buf, size_t len);
static req_handler_t req_handlers[] = {
    [REQ_LOOPBACK]      = req_loopback,
    [REQ_MEM_INFO]      = req_mem_info,
    [REQ_MEM_READ]      = req_mem_read,
    [REQ_MEM_WRITE]     = req_mem_write,
    [REQ_MEM_FILL]      = req_mem_fill,
    [REQ_EXEC]          = req_exec,
    [REQ_POWER_OFF]     = req_power_off,
};

void thunder_req_handler(uint16_t index, const void *buf, size_t len)
{
    if (index >= COUNTOF(req_handlers)) {
        puts("out of range");
        return;
    }
    req_handlers[index](buf, len);
}
