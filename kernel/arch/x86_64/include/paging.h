
#pragma once

#include <stdint.h>

#define PTE_FLAG_PRESENT 0ULL
#define PTE_FLAG_WRITABLE 1ULL
#define PTE_FLAG_USER 2ULL
#define PTE_FLAG_WRITE_THROUGH 3ULL
#define PTE_FLAG_NO_CACHE 4ULL
#define PTE_FLAG_ACCESSED 5ULL
#define PTE_FLAG_DIRTY 6ULL
#define PTE_FLAG_PAT 7ULL
#define PTE_FLAG_GLOBAL 8ULL

typedef struct [[gnu::packed]] {
    uint64_t pte;
    // uint8_t present: 1;
    // uint8_t readWrite: 1;
    // uint8_t userSupervisor: 1;
    // uint8_t writeThrough: 1;
    // uint8_t cacheDisable: 1;
    // uint8_t accessed: 1;
    // uint8_t dirty: 1;
    // uint8_t pageAttributeTable: 1;

    // uint8_t global: 1;
    // uint8_t availableLow: 3;

    // uint64_t address: 39;

    // uint8_t reserved: 1;
    // uint8_t availableHigh: 7;
    // uint8_t protectionKey: 4;
    // uint8_t executeDisable: 1;

} pageTableEntry_t;

