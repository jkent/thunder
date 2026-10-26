#pragma once

#include <stdio.h>


#define LOG_LEVEL_NONE      0
#define LOG_LEVEL_ERROR     10
#define LOG_LEVEL_WARNING   20
#define LOG_LEVEL_NOTICE    30
#define LOG_LEVEL_INFO      40
#define LOG_LEVEL_VERBOSE   50
#define LOG_LEVEL_DEBUG     60
#define LOG_LEVEL_TRACE     70

#ifndef CFG_LOG_LEVEL_DEFAULT
#define CFG_LOG_LEVEL_DEFAULT LOG_LEVEL_TRACE
#endif

#ifndef CFG_LOG_LEVEL
#define CFG_LOG_LEVEL CFG_LOG_LEVEL_DEFAULT
#endif

#define ERROR(fmt, ...) ({ \
    if (CFG_LOG_LEVEL >= LOG_LEVEL_ERROR)   { \
        fprintf(stderr, "E: " fmt "\n", ##__VA_ARGS__); \
    } \
})
#define WARNING(fmt, ...) ({ \
    if (CFG_LOG_LEVEL >= LOG_LEVEL_WARNING)    { \
        fprintf(stderr, "W: " fmt "\n", ##__VA_ARGS__); \
    } \
})
#define NOTICE(fmt, ...) ({ \
    if (CFG_LOG_LEVEL >= LOG_LEVEL_NOTICE)  { \
        fpritnf(stderr, "N: " fmt "\n", ##__VA_ARGS__); \
    } \
})
#define INFO(fmt, ...) ({ \
    if (CFG_LOG_LEVEL >= LOG_LEVEL_INFO)    { \
        fprintf(stderr, "I: " fmt "\n", ##__VA_ARGS__); \
    } \
})
#define VERBOSE(fmt, ...) ({ \
    if (CFG_LOG_LEVEL >= LOG_LEVEL_VERBOSE) { \
        fprintf(stderr, "V: " fmt "\n", ##__VA_ARGS__); \
    } \
})
#define DEBUG(fmt, ...) ({ \
    if (CFG_LOG_LEVEL >= LOG_LEVEL_DEBUG)   { \
        fprintf(stderr, "D: " fmt "\n", ##__VA_ARGS__); \
    } \
})
#define TRACE(fmt, ...) ({ \
    if (CFG_LOG_LEVEL >= LOG_LEVEL_TRACE)   { \
        fprintf(stderr, "T: %s:%d: " fmt "\n", __FILE__, __LINE__, ##__VA_ARGS__); \
    } \
})
