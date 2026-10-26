/*
 * SPDX-FileCopyrightText: Copyright (C) 2026 Jeff Kent <jeff@jkent.net>
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdint.h>


static inline uint8_t io_read8(const uintptr_t addr)
{
	return *(volatile uint8_t*) addr;
}

static inline void io_write8(const uintptr_t addr, const uint8_t value)
{
	*(volatile uint8_t*) addr = value;
}

static inline void io_clrbits8(const uintptr_t addr, const uint8_t clear)
{
	io_write8(addr, io_read8(addr) & ~clear);
}

static inline void io_setbits8(const uintptr_t addr, const uint8_t set)
{
	io_write8(addr, io_read8(addr) | set);
}

static inline void io_clrsetbits8(const uintptr_t addr, const uint8_t clear, const uint8_t set)
{
	io_write8(addr, (io_read8(addr) & ~clear) | set);
}

static inline uint16_t io_read16(const uintptr_t addr)
{
	return *(volatile uint16_t*) addr;
}

static inline void io_write16(const uintptr_t addr, const uint16_t value)
{
	*(volatile uint16_t*) addr = value;
}

static inline void io_clrbits16(const uintptr_t addr, const uint16_t clear)
{
	io_write16(addr, io_read16(addr) & ~clear);
}

static inline void io_setbits16(const uintptr_t addr, const uint16_t set)
{
	io_write16(addr, io_read16(addr) | set);
}

static inline void io_clrsetbits16(const uintptr_t addr, const uint16_t clear, const uint16_t set)
{
	io_write16(addr, (io_read16(addr) & ~clear) | set);
}

static inline uint32_t io_read32(const uintptr_t addr)
{
	return *(volatile uint32_t*) addr;
}

static inline void io_write32(const uintptr_t addr, const uint32_t value)
{
	*(volatile uint32_t*) addr = value;
}

static inline void io_clrbits32(const uintptr_t addr, const uint32_t clear)
{
	io_write32(addr, io_read32(addr) & ~clear);
}

static inline void io_setbits32(const uintptr_t addr, const uint32_t set)
{
	io_write32(addr, io_read32(addr) | set);
}

static inline void io_clrsetbits32(const uintptr_t addr, const uint32_t clear, const uint32_t set)
{
	io_write32(addr, (io_read32(addr) & ~clear) | set);
}

static inline uint64_t io_read64(const uintptr_t addr)
{
	return *(volatile uint64_t*) addr;
}

static inline void io_write64(const uintptr_t addr, const uint64_t value)
{
	*(volatile uint64_t*) addr = value;
}

static inline void io_clrbits64(const uintptr_t addr, const uint64_t clear)
{
	io_write64(addr, io_read64(addr) & ~clear);
}

static inline void io_setbits64(const uintptr_t addr, const uint64_t set)
{
	io_write64(addr, io_read64(addr) | set);
}

static inline void io_clrsetbits64(const uintptr_t addr, const uint64_t clear, const uint64_t set)
{
	io_write64(addr, (io_read64(addr) & ~clear) | set);
}
