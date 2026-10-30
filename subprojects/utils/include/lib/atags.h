#pragma once

#include <stdint.h>

#include "lib/macros.h"


#define ATAG_NONE 0x00000000
struct atag_header {
    uint32_t size;
    uint32_t tag;
};

#define ATAG_NONE 0x00000000
struct atag_none {
    struct atag_header hdr;
};

#define ATAG_CORE 0x54410001
#define ATAG_CORE_READONLY BIT(0);
struct atag_core {
    struct atag_header hdr;
    uint32_t flags;
    uint32_t pagesize;
    uint32_t rootdev;
};

#define ATAG_MEM 0x54410002
struct atag_mem32 {
    struct atag_header hdr;
    uint32_t size;
    uint32_t start; /* physical start address */
};

#define ATAG_VIDEOTEXT 0x54410003
struct atag_videotext {
    struct atag_header hdr;
    uint8_t x;
    uint8_t y;
    uint16_t video_page;
    uint8_t video_mode;
    uint8_t video_cols;
    uint16_t ega_bx;
    uint8_t video_lines;
    uint8_t video_isvga;
    uint16_t video_points;
};

#define ATAG_RAMDISK 0x54410004
#define ATAG_RAMDISK_LOAD BIT(0)
#define ATAG_RAMDISK_PROMPT BIT(1)
struct atag_ramdisk {
    struct atag_header hdr;
    uint32_t flags;
    uint32_t size; /* decompressed size in kb */
    uint32_t start; /* starting block */
};

#define ATAG_INITRD 0x54420005
struct atag_initrd {
    struct atag_header hdr;
    uint32_t start; /* physical start address */
    uint32_t size; /* size of compressed initrd in bytes */
};

#define ATAG_SERIALNR 0x54410006
struct atag_serialnr {
    struct atag_header hdr;
    uint32_t low;
    uint32_t high;
};

#define ATAG_REVISION 0x54410007
struct atag_revision {
    struct atag_header hdr;
    uint32_t rev;
};

#define ATAG_VIDEOLFB 0x54410008
struct atag_videolfb {
    struct atag_header hdr;
    uint16_t lfb_width;
    uint16_t lfb_height;
    uint16_t lfb_depth;
    uint16_t lfb_linelength;
    uint16_t lfb_base;
    uint16_t lfb_size;
    uint8_t red_size;
    uint8_t red_pos;
    uint8_t green_size;
    uint8_t green_pos;
    uint8_t blue_size;
    uint8_t blue_pos;
    uint8_t rsvd_size;
    uint8_t rsvd_pos;
};

#define ATAG_CMDLINE 0x54410009
struct atag_cmdline {
    struct atag_header hdr;
    char cmdline[0];
};

void *build_atags(const char *cmdline, size_t cmdline_len);
