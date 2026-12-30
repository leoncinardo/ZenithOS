
#pragma once

#include <stdint.h>

struct fontStruct {
    const uint8_t *bitmap;
    uint8_t width;
    uint8_t height;

};

extern const struct fontStruct font8x16;