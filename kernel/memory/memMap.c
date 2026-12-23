
#include <stdint.h>
#include <stddef.h>

#include <memory/include/memMap.h>

#include <limine.h>
#include <limine/include/limineRequests.h>

#include <graphics/include/print.h>
#include <include/utils.h>
#include <include/assert.h>


uint64_t hhdmOffset;
static uintptr_t highestMemAddr;
static uint64_t totalMemory = 0;
uint64_t totalUsableMemory = 0;


uint64_t getHhdmOffset(void) {
    return hhdmOffset;
}


uintptr_t getHighestMemAddr(void) {
    return highestMemAddr;
}


uint64_t getTotalMem(void) {
    return totalMemory;
}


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


void memMapInit(void) {
    ASSERT(limineMemmapRequest.response && limineHhdmRequest.response && limineExecAddrRequest.response);

    struct limine_memmap_entry **memmapEntries = limineMemmapRequest.response->entries;
    hhdmOffset = limineHhdmRequest.response->offset;

	for (size_t i = 0; i < limineMemmapRequest.response->entry_count; i++) {
        const uint64_t entryType = memmapEntries[i]->type;
        const size_t entrySize = memmapEntries[i]->length;

        if (!entrySize) continue;
        if (entryType != LIMINE_MEMMAP_USABLE &&
            entryType != LIMINE_MEMMAP_BOOTLOADER_RECLAIMABLE &&
            entryType != LIMINE_MEMMAP_ACPI_RECLAIMABLE) continue;

        totalMemory += entrySize;

        const uintptr_t tempHighestAddr = memmapEntries[i]->base + entrySize;
        if (tempHighestAddr > highestMemAddr) highestMemAddr = tempHighestAddr;
        
		if (entryType == LIMINE_MEMMAP_USABLE) totalUsableMemory += entrySize;
	}

    highestMemAddr = ALIGN_UP(highestMemAddr, SIZE_4KB);
}