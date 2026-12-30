
#pragma once

#include <stdint.h>
#include <stddef.h>

#include <limine.h>


typedef enum memmapEntryType : uint64_t {
    MEMMAP_USABLE = LIMINE_MEMMAP_USABLE,
    MEMMAP_BOOT_RECLAIMABLE = LIMINE_MEMMAP_BOOTLOADER_RECLAIMABLE,
    MEMMAP_ACPI_RECLAIMABLE = LIMINE_MEMMAP_ACPI_RECLAIMABLE

} memmapEntryType_t;

typedef struct memmapEntry {
    uintptr_t base;
    size_t size;
    memmapEntryType_t type;

} memmapEntry_t;

struct memmap {
    memmapEntry_t *start;
    size_t entryCount;

};


extern struct memmap memmap;
extern uint64_t bootHhdmOffset;
extern uintptr_t highestMemAddr;
extern size_t totalMem;
extern size_t totalUsableMem;
extern size_t usableMemBeforeReclaim;


void memmapReclaimMem(void);
void memMapPrint(void);
void memMapInit(void);
