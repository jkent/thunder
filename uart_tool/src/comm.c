#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#include "driver/uart.h"


void comm_send(const void *buf, const uint8_t len)
{
    uint8_t sum = 0x55 + len;
    uart0_putch(len, true);
    for (int i = 0; i < len; i++) {
        uart0_putch(((uint8_t *)buf)[i], true);
        sum += ((uint8_t *)buf)[i];
    }
    uart0_putch(sum, true);
}

uint8_t comm_recv(void *buf, const uint8_t max_len)
{
    uint8_t len;
    uint8_t sum;

    do {
        do {
            len = uart0_getch(true);
        } while (len > max_len);
        sum = 0x55 + len;
        for (int i = 0; i < len; i++) {
            ((uint8_t *)buf)[i] = uart0_getch(true);
            sum += ((uint8_t *)buf)[i];
        }
    } while (sum != uart0_getch(true));

    return len;
}
