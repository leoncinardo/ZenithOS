
#pragma once

#include <stdint.h>
#include <stddef.h>

#define PTE_FLAG_PRESENT 1ULL
#define PTE_FLAG_WRITABLE (1ULL << 1)
#define PTE_FLAG_USER (1ULL << 2)
#define PTE_FLAG_PWT (1ULL << 3)
#define PTE_FLAG_PCD (1ULL << 4)
#define PTE_FLAG_ACCESSED (1ULL << 5)
#define PTE_FLAG_DIRTY (1ULL << 6)

#define PTE_FLAG_PAGE_SIZE (1ULL << 7)
#define PTE_FLAG_4KB_PAT (1ULL << 7)

#define PTE_FLAG_GLOBAL (1ULL << 8)
#define PTE_FLAG_HUGE_PAT (1ULL << 12)
#define PTE_FLAG_XD (1ULL << 63)

void *translateLinearAddr(const uintptr_t pml4, const uintptr_t linearAddr);
void pagingMapRange(const uintptr_t pml4, uintptr_t virtAddr, uintptr_t baseAddr, const size_t regionSize, const uint64_t flags);