
#include <stdint.h>
#include <stddef.h>

#include <memory/memMap.h>
#include <memory/bumpAlloc.h>

#include <limine.h>
#include <limine/bootloader.h>

#include <x86_64/specifics.h>

#include <graphics/print.h>
#include <utils.h>


uintptr_t highestMemAddr;
size_t totalMem = 0;
size_t totalUsableMem = 0;
size_t usableMemBeforeReclaim = 0;

struct memmap memmap;


void memMapPrint(void) {
    struct limine_memmap_entry **memmapEntries = limineMemmapRequest.response->entries;
    kPrintf(KLOG_INFO "Obtained memory map from Limine\n");

    kPrintf("+-------+--------------------+--------------------+------+\n| Index | Base               | Length             | Type |\n+-------+--------------------+--------------------+------+\n");
    
    for (size_t i = 0; i < limineMemmapRequest.response->entry_count; i++) {
        if (memmapEntries[i]->type == LIMINE_MEMMAP_BAD_MEMORY ||
            memmapEntries[i]->type == LIMINE_MEMMAP_RESERVED) continue;

        kPrintf("|\x1b[33m %05d \x1b[37m|\x1b[36m %#018x \x1b[37m|\x1b[35m %#018x \x1b[37m|\x1b[34m %04d \x1b[37m|\n", \
            i, \
            memmapEntries[i]->base, \
            memmapEntries[i]->length, \
            memmapEntries[i]->type);
    }

    kPrintf("+-------+--------------------+--------------------+------+\n");
}


void memmapReclaimMem(void) {
    for (size_t i = 0; i < memmap.entryCount; i++) {
        if (memmap.start[i].type != MEMMAP_BOOT_RECLAIMABLE) continue;

        // Can't merge entries that are usable since memmap.base is an array
        memmap.start[i].type = MEMMAP_USABLE;
        totalUsableMem += memmap.start[i].size;
    }

    kPrintf("\n" KLOG_INFO "reclaimed %llu KiB of memory\n", (totalUsableMem - usableMemBeforeReclaim) >> 10);
}


void memMapInit(void) {
    struct limine_memmap_entry **memmapEntries = limineMemmapRequest.response->entries;
    const size_t entryCount = limineMemmapRequest.response->entry_count;

    memmap.start = bumpAlloc(entryCount * sizeof(struct memmapEntry), sizeof(struct memmapEntry));
    memmap.entryCount = entryCount;

	for (size_t i = 0; i < entryCount; i++) {
        const uintptr_t entryBase = memmapEntries[i]->base;
        const size_t entrySize = memmapEntries[i]->length;
        const uint64_t entryType = memmapEntries[i]->type;

        memmap.start[i] = (memmapEntry_t) {
            .base = entryBase,
            .size = entrySize,
            .type = entryType
        };

        if (entryType != LIMINE_MEMMAP_USABLE &&
            entryType != LIMINE_MEMMAP_BOOTLOADER_RECLAIMABLE &&
            entryType != LIMINE_MEMMAP_ACPI_RECLAIMABLE) continue;

        totalMem += entrySize;

        const uintptr_t tempHighestAddr = entryBase + entrySize;
        if (tempHighestAddr > highestMemAddr) highestMemAddr = tempHighestAddr;

		if (entryType == LIMINE_MEMMAP_USABLE) totalUsableMem += entrySize;
	}

    highestMemAddr = ALIGN_UP(highestMemAddr, SIZE_4KB);
    usableMemBeforeReclaim = totalUsableMem;
}