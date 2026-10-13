#include <stdint.h>

#include "driver/spi.h"
#include "driver/timer.h"
#include "lib/io.h"
#include "mach/gpio.h"
#include "mach/spi.h"


void spi_init(void)
{
    io_setbits32(GPIOB_BASE + GPIO_OUT, 0x00001000);
    io_clrsetbits32(GPIOB_BASE + GPIO_OUTENB, 0x0000F000, 0x0000B000);
    io_clrsetbits32(GPIOB_BASE + GPIO_ALTFNL, 0xFF000000, 0x54000000);

    /* Configure core clock for 9.6 MHz */
    io_write32(SPI0_BASE + SPI_CLKGEN, SPI_CLKGEN_CLKDIV(15) | SPI_CLKGEN_CLKSRCSEL_PLL1);
    io_write32(SPI0_BASE + SPI_CLKENB, SPI_CLKENB_PCLKMODE | SPI_CLKENB_CLKGENENB);

    /* Configure SPI up for 1.92 MHz */
    io_write16(SPI0_BASE + SPI_CONT0, SPI_CONT0_ENB | SPI_CONT0_NUMBIT(8) | SPI_CONT0_DIVCNT(5));
    io_write16(SPI0_BASE + SPI_CONT1, SPI_CONT1_SPI_MODE | SPI_CONT1_SCLKPOL);
}

void spi_select(bool enable)
{
    if (enable) {
        io_clrbits32(GPIOB_BASE + GPIO_OUT, 0x00001000);
    } else {
        io_setbits32(GPIOB_BASE + GPIO_OUT, 0x00001000);
    }
}

uint8_t spi_xfer8(uint8_t value)
{
    io_write8(SPI0_BASE + SPI_DATA, value);
    while (io_read16(SPI0_BASE + SPI_STATUS) & SPI_STATUS_RFFEMPTY)
        ;
    return io_read8(SPI0_BASE + SPI_DATA);
}

uint16_t spi_xfer16(uint16_t value)
{
    return spi_xfer8(value >> 8) << 8 | spi_xfer8(value);
}

uint32_t spi_xfer24(uint32_t value)
{
    return spi_xfer8(value >> 16) << 16 | spi_xfer8(value >> 8) << 8 | spi_xfer8(value);
}
