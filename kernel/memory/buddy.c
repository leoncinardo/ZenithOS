
/* The idea is to implement a (functioning) buddy allocator

https://kernel-internals.org/mm/page-allocator/

*NOTE: Limine guarantees that the base address and length of USABLE memory map
* entries are page-aligned, not of other types!
 
All blocks are refered to as pages.
**Magic formula**: index of buddy = index of block ^ block size

When adding a block to a free list a LIFO policy is used, meaning
the memory associated to that block has a higher probability of being in cache.

Every page by default is set as invalid, so any page that is not meant
to be allocated/deallocated will not be.

TODO:
    - write better code??
 
*/


#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#include <memory/include/buddy.h>
#include <memory/include/memMap.h>

#include <limine.h>
#include <limine/include/limineRequests.h>

#include <include/assert.h>
#include <include/utils.h>
#include <include/string.h>

#include <graphics/include/print.h>



static const struct {
    const char *name;
    enum zoneType type;

    uint64_t end;

} zoneDef[] = {
    {"ZONE_DMA",      ZONE_DMA,      SIZE_16MB},
    {"ZONE_DMA32",    ZONE_DMA32,    SIZE_4GB},
    {"ZONE_NORMAL",   ZONE_NORMAL,   UINT64_MAX}

};

static struct {
    size_t totalPages;

    struct zone zones[ZONE_COUNT];

} buddy = {0};


extern const uint64_t K_MEMORY_START_PTR[];
extern const uint64_t K_MEMORY_END_PTR[];

extern uint64_t hhdmOffset;
extern uint64_t totalUsableMemory;

// I'll keep variables of the page frame array here, instead of inside of the buddy struct, because I can
static page_t *pfArray = NULL;
static uintptr_t pfArrayBase;
static size_t pfArraySizeRaw;
static size_t pfArraySize;



// -- Helper functions --



static inline uint64_t roundUpPow2(const uint64_t num) {
    if (num == UINT64_MAX) {
        return 0;

    } else if (num <= 1) {
        return 1; // I don't think this check is needed. We'll see

    } else return 1ULL << (64 - __builtin_clzll(num - 1));
}

static inline void *toVirtHhdm(uintptr_t address) {
    return (void *)(address + hhdmOffset);
}

static inline uint64_t toPhysHHDM(void *address) {
    return (uint64_t)address - hhdmOffset;
}



// -- Functions to manage pages and free lists --

// I've separated code in many small functions to better integrate changes
// later on, without changing many lines throught the code


// This is the magic formula
static inline uint64_t findBuddyPfn(const uint64_t pfn, const uint32_t order) {
    return pfn ^ (1 << order);
}

static inline page_t *getPageFromPfn(const uint64_t pfn) {
    return &pfArray[pfn];
}

static inline page_t *getPageFromFreeList(const uint32_t order, const uint32_t zone) {
    return buddy.zones[zone].freeLists[order].dummy.next;
}

static inline void incFreeListCount(const uint32_t order, const uint32_t zone) {
    buddy.zones[zone].freeLists[order].freePages++;
}

static inline void decFreeListCount(const uint32_t order, const uint32_t zone) {
    buddy.zones[zone].freeLists[order].freePages--;
}


static inline uint32_t getPageOrder(const page_t *page) {
    return page->position & 0x0000FFFFU;
}

static inline uint32_t getPageZone(const page_t *page) {
    return (page->position >> 16) & 0x0000FFFFU;
}

static inline void setPageOrder(page_t *page, uint32_t order) {
    page->position = (page->position & 0xFFFF0000U) | order;
}

static inline void setPageZone(page_t *page, uint32_t zone) {
    page->position = (page->position & 0x0000FFFFU) | (zone << 16);
}

static inline void setPageAsUsable(page_t *page) {
    page->flags |= (PAGE_FLAGS_VALID | PAGE_FLAGS_FREE);
}

static inline void setPageAsUsed(page_t *page) {
    page->flags &= ~PAGE_FLAGS_FREE;
}

static inline void clearPageFlags(page_t *page, const uint32_t flags) {
    page->flags &= ~flags;
}

static inline void setPageFlags(page_t *page, const uint32_t flags) {
    page->flags |= flags;
}


static inline void freeListPop(page_t *page) {
    // Note that it works even for the dummy node
    page->prev->next = page->next;
    page->next->prev = page->prev;

    // page->prev = NULL;
    // page->next = NULL;
}

// Since replacing the dummy node as the "artificial" head of the free list would be bad,
// we'll add the block between the dummy node and it's next node
static inline void __freeListPushHead(page_t *page, const uint32_t order, const uint32_t zone) {
    page_t *dummy = &buddy.zones[zone].freeLists[order].dummy;
    page_t *nextNode = dummy->next;

    dummy->next = page;
    
    page->prev = dummy;
    page->next = nextNode;

    nextNode->prev = page;
}

static inline void __freeListPushTail(page_t *page, const uint32_t order, const uint32_t zone) {
    page_t *dummy = &buddy.zones[zone].freeLists[order].dummy;
    page_t *lastNode = dummy->prev;

    lastNode->next = page;

    page->prev = lastNode;
    page->next = dummy;

    dummy->prev = page;
}

static inline void freeListPushHead(page_t *page, const uint32_t order, const uint32_t zone) {
    __freeListPushHead(page, order, zone);
    incFreeListCount(order, zone);

    setPageOrder(page, order);
    setPageZone(page, zone);
    setPageAsUsable(page);
}

static inline void freeListPushTail(page_t *page, const uint32_t order, const uint32_t zone) {
    __freeListPushTail(page, order, zone);
    incFreeListCount(order, zone);
    
    setPageOrder(page, order);
    setPageZone(page, zone);
    setPageAsUsable(page);
}

// De-coalesces(splits) blocks from a higher order to a lower order
static inline void freeListSplitBlocks(page_t *page, const uint32_t zone, uint32_t orderHigh, const uint32_t orderLow) {
    while (orderHigh > orderLow) {
        orderHigh--;

        const size_t size = 1ULL << orderHigh;
        page_t *buddyPage = page + size;

        freeListPushHead(buddyPage, orderHigh, zone);
    }

    setPageOrder(page, orderLow);
    setPageZone(page, zone);
    setPageAsUsed(page);
}



// -- Allocation/deallocation --



/* In an effort to reduce fragmentation, in Linux when the buddy of the coalesced block
   of the next order is free, the final block after coalescing gets pushed to the tail of the free list.
   I do not know if it's a good enough criteria to push the block to the tail.
   I do not know better, it's just something I wanted to implement. */
static inline bool isCoalesceLikely(uint64_t pfn, enum zoneType zone, uint32_t order) {
    if (order >= MAX_ORDER - 1) return false;

    pfn &= ~(1ULL << order);
    const uint64_t buddyPfn = findBuddyPfn(pfn, ++order);
    if (UNLIKELY(buddyPfn >= buddy.totalPages)) return false;

    page_t *buddyPage = getPageFromPfn(buddyPfn);
    if (!buddyPage || getPageZone(buddyPage) != zone) return false;

    return (buddyPage->flags & PAGE_FLAGS_FREE) && (getPageOrder(buddyPage) == order);
}


/* Finds first avaiable block of proper size, in the specified zone,
   to return or splits blocks to find one */
static inline page_t *zoneAllocPage(const uint32_t zone, const uint32_t order) {
    uint32_t currOrder = order;

    // Is free list empty?
    while (!buddy.zones[zone].freeLists[currOrder].freePages && currOrder < MAX_ORDER) currOrder++;
    if (UNLIKELY(currOrder >= MAX_ORDER)) return NULL;

    page_t *page = buddy.zones[zone].freeLists[currOrder].dummy.next;

    freeListPop(page);
    decFreeListCount(currOrder, zone);
    setPageAsUsed(page);

    // Now de-coalesce(split) blocks of higher orders than the requested one
    freeListSplitBlocks(page, zone, currOrder, order);

    buddy.zones[zone].pageCount -= PAGES_IN_BLOCK(order);
    return page;
}


// Try to find a page to allocate starting from the "higher" zone
page_t *allocPage(const uint32_t order) {
    if (UNLIKELY(order >= MAX_ORDER)) return NULL;

    const size_t requestedPages = PAGES_IN_BLOCK(order);

    // Reserve all pages in ZONE_DMA. If a page in that zone is needed it
    // must be requested directly
    for (uint32_t currZone = ZONE_COUNT; currZone > ZONE_DMA; --currZone) {
        if (buddy.zones[currZone].pageCount < requestedPages) continue;
        page_t *newPage = zoneAllocPage(currZone, order);

        if (newPage) return newPage;
    }

    return NULL;
}


void freePage(const uintptr_t addr) {
    uint64_t pfn = addr >> PAGE_SIZE_EXP;
    page_t *page = getPageFromPfn(pfn);
    uint32_t currOrder = getPageOrder(page);
    const uint32_t currZone = getPageZone(page);

    // Can't free an already free block or an invalid one
    if (UNLIKELY((page->flags & (PAGE_FLAGS_VALID | PAGE_FLAGS_FREE))
    != (PAGE_FLAGS_VALID | PAGE_FLAGS_FREE))) return;

    buddy.zones[currZone].pageCount += PAGES_IN_BLOCK(currOrder);

    // Now coalesce
    for (; MAX_ORDER - 1 > currOrder; currOrder++) {
        const uint64_t buddyPfn = findBuddyPfn(pfn, currOrder);
        if (UNLIKELY(buddyPfn >= buddy.totalPages)) break;

        page_t *buddyPage = getPageFromPfn(buddyPfn);
        const uint32_t buddyPageZone = getPageZone(buddyPage);
        const uint32_t buddyPageOrder = getPageOrder(buddyPage);

        if (!(buddyPage->flags & PAGE_FLAGS_FREE) ||
            buddyPageOrder != currOrder ||
            buddyPageZone != currZone) break;

        freeListPop(buddyPage);
        decFreeListCount(buddyPageOrder, buddyPageZone);

        // The index of the new block is the lowest of blockIndex and buddyIndex, so the
        // lower one has the bit corresponding to currOrder position set to 0
        pfn &= ~(1ULL << currOrder);
        page = getPageFromPfn(pfn);

        // Update the block with the higher pfn, so only head pages are set
        // as valid AND usable, to keep things consistent
        clearPageFlags(getPageFromPfn(pfn + PAGES_IN_BLOCK(currOrder)), (PAGE_FLAGS_VALID | PAGE_FLAGS_FREE));
    }

    // Update block
    if (isCoalesceLikely(pfn, currZone, currOrder)) {
        freeListPushTail(page, currOrder, currZone);

    } else {
        freeListPushHead(page, currOrder, currZone);
    }
}



// -- Init -- 



/* Adds a usable memory region to the specified zone,
   splitting the region into appropriate sized blocks */
void addRegionToZone(const uint32_t zone, uintptr_t regionStart, uintptr_t regionEnd) {
    regionStart = ALIGN_UP(regionStart, MEM_PAGE_SIZE);
    regionEnd = ALIGN_DOWN(regionEnd, MEM_PAGE_SIZE);

    if (regionStart >= regionEnd) return;
        
    while (regionEnd > regionStart) {
        const uint64_t pfn = regionStart >> PAGE_SIZE_EXP;
        const size_t pageCount = (regionEnd - regionStart) >> PAGE_SIZE_EXP;

        // As a safeguard
        if (UNLIKELY(!pageCount)) break;

        // A block of order n has a pfn which is a multiple of 2^n
        const uint32_t maxOrderPfn = (!pfn) ? (MAX_ORDER - 1) : __builtin_ctzll(pfn);
        uint32_t order = MIN(MAX_ORDER - 1, MIN(maxOrderPfn, LOG2(pageCount)));

        page_t *page = getPageFromPfn(pfn);
        freeListPushHead(page, order, zone);

        // Imagine having to update every single physical pages flags.
        
        buddy.zones[zone].pageCount += PAGES_IN_BLOCK(order);
        regionStart += PAGE_SIZE(order);
    }
}


static void addRegionToZoneEarly(const uint32_t zone, uintptr_t regionStart, const uintptr_t regionEnd) {
    while (regionEnd > regionStart) {
        // We obviously don't mark as usable the region occupied by the page frame array
        if (regionStart >= pfArrayBase && regionStart < pfArrayBase + pfArraySize) {
            regionStart = ALIGN_UP(pfArrayBase + pfArraySize, MEM_PAGE_SIZE);
            continue;
        }

        const uint64_t pfn = regionStart >> PAGE_SIZE_EXP;
        const size_t pageCount = (regionEnd - regionStart) >> PAGE_SIZE_EXP;

        // As a safeguard
        if (UNLIKELY(!pageCount)) break;

        // A block of order n has a pfn which is a multiple of 2^n
        const uint32_t maxOrderPfn = (!pfn) ? (MAX_ORDER - 1) : __builtin_ctzll(pfn);
        uint32_t order = MIN(MAX_ORDER - 1, MIN(maxOrderPfn, LOG2(pageCount)));

        // A page could overlap with the page frame array, so handle that case
        while (order &&
            regionStart < pfArrayBase + pfArraySize &&
            pfArrayBase < regionStart + PAGE_SIZE(order)) order--;

        page_t *page = getPageFromPfn(pfn);
        freeListPushHead(page, order, zone);

        // Imagine having to update every single physical pages flags.
        
        buddy.zones[zone].pageCount += PAGES_IN_BLOCK(order);
        regionStart += PAGE_SIZE(order);
    }
}


void buddyInit(void) {
    const uint64_t entryCount = limineMemmapRequest.response->entry_count;
    struct limine_memmap_entry **memmapEntries = limineMemmapRequest.response->entries;

    // Since entries that are not USABLE or BOOTLOADER_RECLAIMABLE aren't page-aligned and
    // can overlap, the highest memory address could not be divisible by MEM_PAGE_SIZE.
    // In that case we just ignore a few bytes because a page is the smallest referenceable unit of memory(in this context, meaning pages)
    buddy.totalPages = getHighestMemAddr() >> PAGE_SIZE_EXP;
    pfArraySizeRaw = buddy.totalPages * sizeof(struct page);
    pfArraySize = ALIGN_UP(pfArraySizeRaw, MEM_PAGE_SIZE);

    // Let's allocate the array
    for (size_t i = 0; i < entryCount; i++) {
        if (memmapEntries[i]->type != LIMINE_MEMMAP_USABLE) continue;
        if (memmapEntries[i]->length < pfArraySize) continue;

        pfArrayBase = memmapEntries[i]->base;
        pfArray = (page_t *)memset((void *)toVirtHhdm(pfArrayBase), 0, pfArraySizeRaw);

        break;
    }

    ASSERT(pfArray);

    uintptr_t start = 0;
    for (uint32_t i = ZONE_DMA; i < ZONE_COUNT; i++) {
        buddy.zones[i].name = zoneDef[i].name;
        buddy.zones[i].zoneType = zoneDef[i].type;
        buddy.zones[i].startPfn = start >> PAGE_SIZE_EXP;
        
        start = zoneDef[i].end;
        
        // Setup free lists dummy nodes, aka the heads of the free lists
        for (uint32_t k = 0; k < MAX_ORDER; k++) {
            buddy.zones[i].freeLists[k].dummy.prev = &buddy.zones[i].freeLists[k].dummy;
            buddy.zones[i].freeLists[k].dummy.next = &buddy.zones[i].freeLists[k].dummy;
        }
    }

    for (size_t i = 0; i < entryCount; i++) {
        if (memmapEntries[i]->type != LIMINE_MEMMAP_USABLE) continue;

        uintptr_t currAddr = ALIGN_UP(memmapEntries[i]->base, MEM_PAGE_SIZE);
        const uintptr_t entryEnd = ALIGN_DOWN(memmapEntries[i]->base + memmapEntries[i]->length, MEM_PAGE_SIZE);

        if (currAddr >= entryEnd) continue;

        /* An entry which spans in multiple zones needs to be split into individual regions
           to be added to appropriate zones */
        uintptr_t zoneLimit = 0;
        for (uint32_t k = ZONE_DMA; k < ZONE_COUNT; k++) {
            const uintptr_t regionStart = currAddr > zoneLimit ? currAddr : zoneLimit;
            const uintptr_t regionEnd = entryEnd < zoneDef[k].end ? entryEnd : zoneDef[k].end;

            if (regionStart < regionEnd) addRegionToZoneEarly(zoneDef[k].type, regionStart, regionEnd);

            zoneLimit = zoneDef[k].end;
        }
    }


    kPrintf("\n" KLOG_INFO "%llu KB of memory detected, %llu KB usable\n", getTotalMem() >> 10, totalUsableMemory >> 10);
    kPrintf("\t | size of kernel = %#llu KB\n", ((uint64_t)&K_MEMORY_END_PTR - (uint64_t)&K_MEMORY_START_PTR) >> 10);
    kPrintf("\t | size of page frame array = %#llu KB\n", pfArraySizeRaw >> 10);

    kPrintf("\t > Zones <\n");
    for (uint32_t i = ZONE_DMA; i < ZONE_COUNT; i++) kPrintf("\t | %s: page count = %d\n", buddy.zones[i].name, buddy.zones[i].pageCount);
}