
#include <stdint.h>
#include <stddef.h>
#include <memory/include/memMap.h>
#include <limine.h>
#include <limine/include/limineRequests.h>
#include <graphics/include/print.h>
#include <include/utils.h>


uint64_t hhdmOffset;
static uint64_t highestMemAddr;
static uint64_t totalMemory = 0;
uint64_t totalUsableMemory = 0;


uint64_t getHhdmOffset(void) {
    return hhdmOffset;
}


uint64_t getHighestMemAddr(void) {
    return highestMemAddr;
}


uint64_t getTotalMem(void) {
    return totalMemory;
}


void memMapPrint(void) {
    struct limine_memmap_entry **memmapEntries = limineMemmapRequest.response->entries;
    kPrintf(KLOG_INFO "got memory map from Limine. Total entries: %d\n", limineMemmapRequest.response->entry_count);

    kPrintf("+-------+--------------------+--------------------+------+\n| Index | Base               | Length             | Type |\n+-------+--------------------+--------------------+------+\n");
    
    for (size_t i = 0; i < 31; i++) {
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


int memMapInit(void) {
    // So by now paging is already enabled by Limine. Let's do some checks just to be sure
    if (!liminePagingRequest.response || !limineHhdmRequest.response || !limineExecAddrRequest.response) {
        kPrintf(KLOG_ERROR "bootloader responses are missing!\n");
        return 1;
    }

    struct limine_memmap_entry **memmapEntries = limineMemmapRequest.response->entries;
    hhdmOffset = limineHhdmRequest.response->offset;

	for (size_t i = 0; i < limineMemmapRequest.response->entry_count; i++) {
        const uint64_t entryType = memmapEntries[i]->type;
        if (entryType == LIMINE_MEMMAP_RESERVED ||
            entryType == LIMINE_MEMMAP_BAD_MEMORY) continue;

        const uint64_t entryLength = memmapEntries[i]->length;
        totalMemory += entryLength;

        const uint64_t tempHighestAddr = memmapEntries[i]->base + entryLength;
        if (tempHighestAddr > highestMemAddr) highestMemAddr = tempHighestAddr;
        
		if (entryType == LIMINE_MEMMAP_USABLE) totalUsableMemory += entryLength;
	}

    highestMemAddr = ALIGN_UP(highestMemAddr, SIZE_4KB);
    return 0;
}