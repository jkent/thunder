#pragma once

#include <stdint.h>


typedef struct font font_t;

struct font {
    uint8_t width;
    uint8_t height;
    uint8_t first;
    uint8_t last;
    uint8_t data[];
};

extern const font_t font_8x16;
