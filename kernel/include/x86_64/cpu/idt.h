
#pragma once

#include <stdint.h>

#define IDT_ENTRIES 256 // Entries > 256 are ignored

enum idtEntryFlags : uint8_t {
    IDT_ENTRY_KERNEL_INT = 0x8E,
    IDT_ENTRY_KERNEL_TRAP
};


void idtInit(void);