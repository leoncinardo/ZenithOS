
#pragma once

#include <stdint.h>
#include <stddef.h>
#include <include/utils.h>

#define MEM_PAGE_SIZE SIZE_4KB
#define PAGE_SIZE_EXP 12 // 2^12 = 4KB aka page size

#define MAX_ORDER 10 // Till 2^12 * 2^10 = 2^22 size (4MB)
#define PAGE_SIZE(order) (1ULL << (PAGE_SIZE_EXP + (order)))
#define PAGES_IN_BLOCK(order) (1ULL << (order))

#define PAGE_FLAGS_VALID (1U << 0)
#define PAGE_FLAGS_FREE (1U << 1)

#define ZONE_COUNT 3

/* *NOTE: it's important for the buddys logic that zones are defined
in order of size of memory covered. */
enum zoneType : uint32_t {
    ZONE_DMA,
    ZONE_DMA32,
    ZONE_NORMAL

};


/*
 *FLAGS:
    bit 0: 0 = invalid, 1 = valid
    bit 1: 0 = used, 1 = free
    bit 2: 0 = normal, 1 = head of an allocated block
*/
typedef struct page {
    uint32_t position; // Order(bits 0..15) and zone(bits 16..31)
    uint32_t flags;
    struct page *next;
    struct page *prev;

} page_t;


/* A dummy node is used to act as the head of a free list.
   Doing so dummy.prev and dummy.next are always non-NULL, therefore
   eliminating the need of checking wheter they're NULL or not. */
struct freeList {
    page_t dummy; // Head of free list
    size_t freePages;

};


struct zone {
    struct freeList freeLists[MAX_ORDER];

    const char *name;
    enum zoneType zoneType;
    uint64_t startPfn;
    size_t pageCount;
};



void *buddyAllocPage(const uint32_t order);
void buddyFreePage(const uintptr_t addr);
void buddyInit(void);
