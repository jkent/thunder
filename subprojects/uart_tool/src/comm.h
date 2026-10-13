#include <stdint.h>


void comm_send(const void *buf, const uint8_t len);
uint8_t comm_recv(void *buf, const uint8_t max_len);
