
/* See Chapter 5, Volume 3 of Intel SDM, mainly Chapter 5.2 onwards.

For now only support for 4-level paging is being implemented.
I assume 2MB pages are supported.

pagingMap* functions assume they can work with 1GB pages, so don't call
them when they aren't supported

*/


#include <stdint.h>

#include <arch/x86_64/cpu/include/cpuid.h>
#include <arch/x86_64/memory/include/pageTables.h>
#include <arch/x86_64/memory/include/pagingUtils.h>
#include <arch/x86_64/include/specifics.h>
#include <memory/include/buddy.h>

#include <limine/include/limineRequests.h>

#include <include/utils.h>
#include <include/assert.h>
#include <include/string.h>



// -- Page tables manipulation --



void *translateLinearAddr(const uintptr_t pml4, const uintptr_t linearAddr) {
    uintptr_t currentPml = pml4;
    size_t currentLevel = getHighestPageMapLevel();
    const bool supports1gbPages = cpuidSupports1gbPages();

    for (; currentLevel && currentPml; currentLevel--) {
        uint64_t *selectedPte = (uint64_t *)HHDM_TO_VIRT(currentPml | getPteOffsetFromLinearAddr(linearAddr, currentLevel));
        uint64_t pte = *selectedPte;

        // Can't translate through an entry that is non-present
        if (!(pte & PTE_FLAG_PRESENT)) break;

        // Check if PDPTE/Page-Directory entry references a 1GB/2MB page
        if (((supports1gbPages && currentLevel == 3) || currentLevel == 2) && (pte & PTE_FLAG_PAGE_SIZE)) {
            const uint64_t mask = (currentLevel == 3) ? 0x3FFF'FFFFULL : 0x001F'FFFFULL;

            return (void *)((getPtePhysAddr(pte) & ~mask) | (linearAddr & mask));
        }

        if (currentLevel == 1) return (void *)(getPtePhysAddr(pte) | (linearAddr & 0x0FFFULL));

        currentPml = getPtePhysAddr(pte);
    }

    return NULL;
}


// *NOTE: virtAddr and physAddr need to be page-aligned
void pagingMap4kbPage(const uintptr_t pml4, const uintptr_t virtAddr, const uintptr_t physAddr, const uint64_t flags) {
    uintptr_t currentPml = pml4;
    size_t currentLevel = getHighestPageMapLevel();

    for (; currentLevel && currentPml; currentLevel--) {
        uint64_t *selectedPte = (uint64_t *)HHDM_TO_VIRT(currentPml | getPteOffsetFromLinearAddr(virtAddr, currentLevel));
        uint64_t pte = *selectedPte;

        // If any entry is set as non-present it's invalid(not used)
        if (currentLevel > 1 && !(pte & PTE_FLAG_PRESENT)) {
            const uintptr_t newPml = (uintptr_t)buddyAllocPage(0);
            if (UNLIKELY(!newPml)) return;

            memset((void *)HHDM_TO_VIRT(newPml), 0, MEM_PAGE_SIZE);

            // For PML3/PML2 entries PS(bit 7) must be 0, that's why flagsMask differs
            const uint64_t flagsMask = (currentLevel == 4) ? 0x8000'0000'0000'003FULL : 0x8000'0000'0000'00BFULL;

            // PTE now needs to reference the new page table
            *selectedPte = ((uint64_t)newPml & PTE_PHYS_MASK) | (flags & flagsMask) | PTE_FLAG_PRESENT;
            currentPml = newPml;

            continue;
        }

        // Check if PDPTE/Page-Directory entry references a 1GB/2MB page
        if ((currentLevel == 3 || currentLevel == 2) && (pte & PTE_FLAG_PAGE_SIZE)) return;

        currentPml = getPtePhysAddr(pte);

        if (currentLevel != 1) continue;

        // Yyyoooo so we can map a page?!?!
        pte = (physAddr & 0x000F'FFFF'FFFF'F000ULL) | (flags & 0xF800'0000'0000'01FFULL) | PTE_FLAG_PRESENT;
        *selectedPte = pte;

        if ((cr3Read() & PTE_PHYS_MASK) == pml4) tlbFlush(virtAddr);
        return;
    }
}


void pagingMap2mbPage(const uintptr_t pml4, const uintptr_t virtAddr, const uintptr_t physAddr, const uint64_t flags) {
    uintptr_t currentPml = pml4;
    size_t currentLevel = getHighestPageMapLevel();

    for (; currentLevel >= 2 && currentPml; currentLevel--) {
        uint64_t *selectedPte = (uint64_t *)HHDM_TO_VIRT(currentPml | getPteOffsetFromLinearAddr(virtAddr, currentLevel));
        uint64_t pte = *selectedPte;

        // If any entry is set as non-present it's invalid(not used)
        if (currentLevel > 2 && !(pte & PTE_FLAG_PRESENT)) {
            const uintptr_t newPml = (uintptr_t)buddyAllocPage(0);
            if (UNLIKELY(!newPml)) return;

            memset((void *)HHDM_TO_VIRT(newPml), 0, MEM_PAGE_SIZE);

            const uint64_t flagsMask = (currentLevel == 4) ? 0x8000'0000'0000'003FULL : 0x8000'0000'0000'00BFULL;
            *selectedPte = ((uint64_t)newPml & PTE_PHYS_MASK) | (flags & flagsMask) | PTE_FLAG_PRESENT;
            currentPml = newPml;

            continue;
        }

        // Check if PDPTE/Page-Directory entry references a 1GB/2MB page
        if (currentLevel == 3 && (pte & PTE_FLAG_PAGE_SIZE)) return;

        currentPml = getPtePhysAddr(pte);

        if (currentLevel != 2) continue;

        pte = (physAddr & 0x000F'FFFF'FFE0'0000ULL) | (flags & 0xF800'0000'0000'11FFULL) | PTE_FLAG_PRESENT | PTE_FLAG_PAGE_SIZE;
        *selectedPte = pte;

        if ((cr3Read() & PTE_PHYS_MASK) == pml4) tlbFlush(virtAddr);
        return;
    }
}


void pagingMap1gbPage(const uintptr_t pml4, const uintptr_t virtAddr, const uintptr_t physAddr, const uint64_t flags) {
    uintptr_t currentPml = pml4;
    size_t currentLevel = getHighestPageMapLevel();

    for (; currentLevel >= 3 && currentPml; currentLevel--) {
        uint64_t *selectedPte = (uint64_t *)HHDM_TO_VIRT(currentPml | getPteOffsetFromLinearAddr(virtAddr, currentLevel));
        uint64_t pte = *selectedPte;

        // If any entry is set as non-present it's invalid(not used)
        if (currentLevel > 3 && !(pte & PTE_FLAG_PRESENT)) {
            const uintptr_t newPml = (uintptr_t)buddyAllocPage(0);
            if (UNLIKELY(!newPml)) return;

            memset((void *)HHDM_TO_VIRT(newPml), 0, MEM_PAGE_SIZE);

            *selectedPte = ((uint64_t)newPml & PTE_PHYS_MASK) | (flags & 0x8000'0000'0000'003FULL) | PTE_FLAG_PRESENT;
            currentPml = newPml;

            continue;
        }

        currentPml = getPtePhysAddr(pte);

        if (currentLevel != 3) continue;

        pte = (physAddr & 0x000F'FFFF'C000'0000ULL) | (flags & 0xF800'0000'0000'11FFULL) | PTE_FLAG_PRESENT | PTE_FLAG_PAGE_SIZE;
        *selectedPte = pte;

        if ((cr3Read() & PTE_PHYS_MASK) == pml4) tlbFlush(virtAddr);
        return;
    }
}


// void pagingUnmapPage(const uintptr_t virtAddr) {
//     uint64_t *currentPml = getHighestPml();
//     size_t currentLevel = getHighestPageMapLevel();

//     for (; currentLevel && currentPml != NULL; currentLevel--) {
//         uint64_t *selectedPte = (uint64_t *)HHDM_TO_VIRT(((uintptr_t)currentPml & PTE_PHYS_MASK) | getPteOffsetFromLinearAddr(virtAddr, currentLevel));
//         uint64_t pte = *selectedPte;

//         if (!(pte & PTE_FLAG_PRESENT)) break;
//         if ((currentLevel == 3 || currentLevel == 2) && (pte & PTE_FLAG_PAGE_SIZE)) {
//             pte &= ~PTE_FLAG_PRESENT;
//             *selectedPte = pte;

//             tlbFlush(virtAddr);
//             return;

//         } else if (currentLevel == 1) {
//             pte &= ~PTE_FLAG_PRESENT;
//             *selectedPte = pte;
            
//             tlbFlush(virtAddr);
//             return;
//         }
        
//         currentPml = (uint64_t *)HHDM_TO_VIRT(getPtePhysAddr(pte));
//     }
// }



// Maps a contiguous physical memory region to a contiguous virtual memory region, using the biggest pages possible
void pagingMapRange(const uintptr_t pml4, uintptr_t virtAddr, uintptr_t baseAddr, const size_t regionSize, const uint64_t flags) {
    virtAddr = ALIGN_DOWN(virtAddr, MEM_PAGE_SIZE);
    baseAddr = ALIGN_DOWN(baseAddr, MEM_PAGE_SIZE);
    size_t size = ALIGN_UP(regionSize, MEM_PAGE_SIZE);

    if (size < SIZE_2MB) {
        while (size) {
            pagingMap4kbPage(pml4, virtAddr, baseAddr, flags);

            virtAddr += MEM_PAGE_SIZE;
            baseAddr += MEM_PAGE_SIZE;
            size -= MEM_PAGE_SIZE;
        }

        return;

    } else if (!cpuidSupports1gbPages() || size < SIZE_1GB) {
        while (size) {
            size_t mappedSize = SIZE_4KB;

            if (size >= SIZE_2MB && IS_ALIGNED(virtAddr, SIZE_2MB) && IS_ALIGNED(baseAddr, SIZE_2MB)) {
                pagingMap2mbPage(pml4, virtAddr, baseAddr, flags);

                mappedSize = SIZE_2MB;

            } else {
                pagingMap4kbPage(pml4, virtAddr, baseAddr, flags);
            }

            virtAddr += mappedSize;
            baseAddr += mappedSize;
            size -= mappedSize;
        }

        return;
    }
        
    while (size) {
        size_t mappedSize = SIZE_4KB;

        if (size >= SIZE_1GB && IS_ALIGNED(virtAddr, SIZE_1GB) && IS_ALIGNED(baseAddr, SIZE_1GB)) {
            pagingMap1gbPage(pml4, virtAddr, baseAddr, flags);

            mappedSize = SIZE_1GB;

        } else if (size >= SIZE_2MB && IS_ALIGNED(virtAddr, SIZE_2MB) && IS_ALIGNED(baseAddr, SIZE_2MB)) {
            pagingMap2mbPage(pml4, virtAddr, baseAddr, flags);

            mappedSize = SIZE_2MB;

        } else {
            pagingMap4kbPage(pml4, virtAddr, baseAddr, flags);
        }

        virtAddr += mappedSize;
        baseAddr += mappedSize;
        size -= mappedSize;
    }
}


