
#pragma once

#include <stdint.h>
#include <stddef.h>

#define PTE_FLAG_PRESENT 1ULL
#define PTE_FLAG_WRITABLE (1ULL << 1)
#define PTE_FLAG_USER (1ULL << 2)
#define PTE_FLAG_WRITE_THROUGH (1ULL << 3)
#define PTE_FLAG_NO_CACHE (1ULL << 4)
#define PTE_FLAG_ACCESSED (1ULL << 5)
#define PTE_FLAG_DIRTY (1ULL << 6)
#define PTE_FLAG_PAGE_SIZE (1ULL << 7)
#define PTE_FLAG_GLOBAL (1ULL << 8)

void *translateLinearAddr(const uintptr_t linearAddr);
void pagingMapRange(const uintptr_t virtAddr, const uintptr_t physAddr, const size_t size, const uint64_t flags);