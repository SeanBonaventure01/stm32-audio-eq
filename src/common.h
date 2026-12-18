#ifndef COMMON_H_
#define COMMON_H_

#include <stdint.h>

#define SAMPLE_RATE_HZ (48000)
#define BUFF_SIZE (1024)

typedef struct {
    uint16_t x;
    uint16_t y;
} point_t;

typedef struct {
    point_t data[BUFF_SIZE];
    size_t len;
} point_buffer_t;

#endif