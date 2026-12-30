
/* Simple bump allocator used to alloc pages before the big boy allocator(buddy allocator)
   takes on the whole show. It's used, for example, to allocate the OSes own memory map

*/

#include <stdint.h>
#include <stddef.h>

#include <memory/bumpAlloc.h>
#include <memory/memMap.h>

#include <limine/bootloader.h>

#include <x86_64/specifics.h>

#include <utils.h>
#include <assert.h>


uint64_t bootHhdmOffset;

size_t bumpUsedEntryIdx = 0;
uintptr_t bumpRegionBase = 0;
uintptr_t bumpRegionEnd = 0;
uintptr_t bumpRegionSize = 0;
uintptr_t bumpLastUsedAddr = 0;



void *bumpAlloc(const size_t size, const size_t align) {
    uintptr_t allocBase = ALIGN_UP(bumpLastUsedAddr, align);
    ASSERT(allocBase + size <= bumpRegionEnd);

    bumpLastUsedAddr = allocBase + size;

    return (void *)(allocBase + bootHhdmOffset);
}


void bumpAllocatorInit(void) {
    struct limine_memmap_entry **memmapEntries = limineMemmapRequest.response->entries;
    bootHhdmOffset = limineHhdmRequest.response->offset;

    // Select the biggest entry
    size_t biggestSize = 0;
    for (size_t i = 0; i < limineMemmapRequest.response->entry_count; i++) {
        if (memmapEntries[i]->type != LIMINE_MEMMAP_USABLE) continue;

        const uintptr_t entryBase = memmapEntries[i]->base;
        const size_t entrySize = memmapEntries[i]->length;
        
        // Skip the memory area that will belong to ZONE_DMA 
        if (entryBase < SIZE_16MB) continue;
        if (entrySize < biggestSize) continue;

        biggestSize = entrySize;
        bumpLastUsedAddr = entryBase;
        bumpRegionBase = entryBase;
        bumpUsedEntryIdx = i;
	}
    
    bumpRegionSize = biggestSize;
    bumpRegionEnd = bumpRegionBase + biggestSize;
}