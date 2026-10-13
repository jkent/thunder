#pragma once

#include <stdbool.h>
#include <stdint.h>


void spi_init(void);
void spi_select(bool enable);
uint8_t spi_xfer8(uint8_t value);
uint16_t spi_xfer16(uint16_t value);
uint32_t spi_xfer24(uint32_t value);
