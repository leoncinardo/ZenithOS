
#pragma once

#include <stdint.h>

typedef struct [[gnu::packed]] {
    uint8_t present: 1;
    uint8_t readWrite: 1;
    uint8_t userSupervisor: 1;
    uint8_t writeThrough: 1;
    uint8_t cacheDisable: 1;
    uint8_t accessed: 1;
    uint8_t dirty: 1;
    uint8_t pageAttributeTable: 1;

    uint8_t global: 1;
    uint8_t availableLow: 3;

    uint64_t address: 39;

    uint8_t reserved: 1;
    uint8_t availableHigh: 7;
    uint8_t protectionKey: 4;
    uint8_t executeDisable: 1;

} pageTableEntry_t;

