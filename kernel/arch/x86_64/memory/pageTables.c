
/* See Chapter 5, Volume 3 of Intel SDM, mainly Chapter 5.2 onwards.

For now only support for 4-level paging is being implemented.
I assume 2MB pages are supported.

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



void *translateLinearAddr(const uintptr_t linearAddr) {
    uint64_t *currentPml = getHighestPml();
    size_t currentLevel = getHighestPageMapLevel();
    const bool supports1gbPages = cpuidSupports1gbPages();

    for (; currentLevel && currentPml != NULL; currentLevel--) {
        uint64_t *selectedPte = (uint64_t *)HHDM_TO_VIRT(((uintptr_t)currentPml & PTE_PHYS_MASK) | getPteOffsetFromLinearAddr(linearAddr, currentLevel));
        uint64_t pte = *selectedPte;

        // Can't translate through an entry that is non-present
        if (!(pte & PTE_FLAG_PRESENT)) break;

        // Check if PDPTE/Page-Directory entry references a 1GB/2MB page
        if (((supports1gbPages && currentLevel == 3) || currentLevel == 2) && (pte & PTE_FLAG_PAGE_SIZE)) {
            const uint64_t mask = (currentLevel == 3) ? 0x000F'FFFF'C000'0000ULL : 0x000F'FFFF'FFE0'0000ULL;

            return (void *)((pte & mask) | (linearAddr & ~mask));
        }
 
        if (currentLevel == 1) return (void *)((pte & PTE_PHYS_MASK) | (linearAddr & ~PTE_PHYS_MASK));
        
        currentPml = (uint64_t *)HHDM_TO_VIRT(getPtePhysAddr(pte));
    }

    return NULL;
}


// *NOTE: virtAddr and physAddr need to be page-aligned
void pagingMap4kbPage(const uintptr_t virtAddr, const uintptr_t physAddr, const uint64_t flags) {
    uint64_t *currentPml = getHighestPml();
    size_t currentLevel = getHighestPageMapLevel();
    const bool supports1gbPages = cpuidSupports1gbPages();

    for (; currentLevel && currentPml != NULL; currentLevel--) {
        uint64_t *selectedPte = (uint64_t *)HHDM_TO_VIRT(((uintptr_t)currentPml & PTE_PHYS_MASK) | getPteOffsetFromLinearAddr(virtAddr, currentLevel));
        uint64_t pte = *selectedPte;

        // If any entry is set as non-present it's invalid(not used)
        if (currentLevel > 1 && !(pte & PTE_FLAG_PRESENT)) {
            void *newPml = (void *)HHDM_TO_VIRT(buddyAllocPage(0));
            if (UNLIKELY(!newPml)) return;

            memset(newPml, 0, MEM_PAGE_SIZE);

            // For PML3/PML2 entries PS(bit 7) must be 0, that's why flagsMask differs
            const uint64_t flagsMask = (currentLevel == 4) ? 0x8000'0000'0000'00BFULL : 0x8000'0000'0000'003FULL;

            // PTE now needs to reference the new page table
            *selectedPte = ((uint64_t)newPml & PTE_PHYS_MASK) | (flags & flagsMask) | PTE_FLAG_PRESENT;
            currentPml = (uint64_t *)HHDM_TO_VIRT(getPtePhysAddr(pte));

            continue;
        }

        // Check if PDPTE/Page-Directory entry references a 1GB/2MB page
        if (supports1gbPages && (currentLevel == 3) && (pte & PTE_FLAG_PAGE_SIZE)) return;
        if ((currentLevel == 2) && (pte & PTE_FLAG_PAGE_SIZE)) return;

        currentPml = (uint64_t *)HHDM_TO_VIRT(getPtePhysAddr(pte));

        if (currentLevel != 1) continue;

        // Yyyoooo so we can map a page?!?!
        pte = (physAddr & 0x000F'FFFF'FFFF'F000ULL) | (flags & 0xF800'0000'0000'01FFULL) | PTE_FLAG_PRESENT;
        *selectedPte = pte;

        tlbFlush(virtAddr);
        return;
    }
}


void pagingMap2mbPage(const uintptr_t virtAddr, const uintptr_t physAddr, const uint64_t flags) {
    uint64_t *currentPml = getHighestPml();
    size_t currentLevel = getHighestPageMapLevel();
    const bool supports1gbPages = cpuidSupports1gbPages();

    for (; currentLevel >= 2 && currentPml != NULL; currentLevel--) {
        uint64_t *selectedPte = (uint64_t *)HHDM_TO_VIRT(((uintptr_t)currentPml & PTE_PHYS_MASK) | getPteOffsetFromLinearAddr(virtAddr, currentLevel));
        uint64_t pte = *selectedPte;

        if (currentLevel > 2 && !(pte & PTE_FLAG_PRESENT)) {
            void *newPml = (void *)HHDM_TO_VIRT(buddyAllocPage(0));
            if (UNLIKELY(!newPml)) return;

            memset(newPml, 0, MEM_PAGE_SIZE);

            const uint64_t flagsMask = (currentLevel == 4) ? 0x8000'0000'0000'00BFULL : 0x8000'0000'0000'003FULL;

            *selectedPte = ((uint64_t)newPml & PTE_PHYS_MASK) | (flags & flagsMask) | PTE_FLAG_PRESENT;
            currentPml = (uint64_t *)HHDM_TO_VIRT(getPtePhysAddr(pte));

            continue;
        }

        if (supports1gbPages && (currentLevel == 3) && (pte & PTE_FLAG_PAGE_SIZE)) return;

        currentPml = (uint64_t *)HHDM_TO_VIRT(getPtePhysAddr(pte));

        if (currentLevel != 2) continue;

        pte = (physAddr & 0x000F'FFFF'FFE0'0000ULL) | (flags & 0xF800'0000'0000'11FFULL) | PTE_FLAG_PRESENT | PTE_FLAG_PAGE_SIZE;
        *selectedPte = pte;

        tlbFlush(virtAddr);
        return;
    }
}


void pagingMap1gbPage(const uintptr_t virtAddr, const uintptr_t physAddr, const uint64_t flags) {
    if (!cpuidSupports1gbPages()) return;

    uint64_t *currentPml = getHighestPml();
    size_t currentLevel = getHighestPageMapLevel();

    for (; currentLevel >= 3 && currentPml != NULL; currentLevel--) {
        uint64_t *selectedPte = (uint64_t *)HHDM_TO_VIRT(((uintptr_t)currentPml & PTE_PHYS_MASK) | getPteOffsetFromLinearAddr(virtAddr, currentLevel));
        uint64_t pte = *selectedPte;

        if (currentLevel > 3 && !(pte & PTE_FLAG_PRESENT)) {
            void *newPml = (void *)HHDM_TO_VIRT(buddyAllocPage(0));
            if (UNLIKELY(!newPml)) return;

            memset(newPml, 0, MEM_PAGE_SIZE);

            const uint64_t flagsMask = (currentLevel == 4) ? 0x8000'0000'0000'00BFULL : 0x8000'0000'0000'003FULL;

            *selectedPte = ((uint64_t)newPml & PTE_PHYS_MASK) | (flags & flagsMask) | PTE_FLAG_PRESENT;
            currentPml = (uint64_t *)HHDM_TO_VIRT(getPtePhysAddr(pte));

            continue;
        }

        currentPml = (uint64_t *)HHDM_TO_VIRT(getPtePhysAddr(pte));

        if (currentLevel != 3) continue;

        pte = (physAddr & 0x000F'FFFF'C000'0000ULL) | (flags & 0xF800'0000'0000'11FFULL) | PTE_FLAG_PRESENT | PTE_FLAG_PAGE_SIZE;
        *selectedPte = pte;

        tlbFlush(virtAddr);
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



// Maps a region with a given size, using the biggest pages possible
// *NOTE: virtAddr and physAddr must have the same offset if they aren't page-aligned
void pagingMapRange(const uintptr_t virtAddr, const uintptr_t physAddr, const size_t size, const uint64_t flags) {
    uintptr_t physAddrAligned = ALIGN_DOWN(physAddr, MEM_PAGE_SIZE);
    uintptr_t virtAddrAligned = ALIGN_DOWN(virtAddr, MEM_PAGE_SIZE);

    // Consider the eventual offset, if virtAddr isn't page-aligned
    size_t sizeAligned = ALIGN_UP(size + (virtAddr - virtAddrAligned), MEM_PAGE_SIZE);

    if (!cpuidSupports1gbPages() || sizeAligned < SIZE_2MB) {
        size_t mappedSize = SIZE_4KB;

        while (sizeAligned) {
            pagingMap4kbPage(virtAddrAligned, physAddrAligned, flags);

            sizeAligned -= mappedSize;
            virtAddrAligned += mappedSize;
            physAddrAligned += mappedSize;
        }

        return;
    }

    if (!cpuidSupports1gbPages() && sizeAligned < SIZE_1GB) {
        while (sizeAligned) {
            size_t mappedSize = SIZE_4KB;

            if (sizeAligned >= SIZE_2MB && IS_ALIGNED(virtAddrAligned, SIZE_2MB) && IS_ALIGNED(physAddrAligned, SIZE_2MB)) {
                pagingMap2mbPage(virtAddrAligned, physAddrAligned, flags);

                mappedSize = SIZE_2MB;

            } else {
                pagingMap4kbPage(virtAddrAligned, physAddrAligned, flags);
            }

            sizeAligned -= mappedSize;
            virtAddrAligned += mappedSize;
            physAddrAligned += mappedSize;
        }

        return;
    }
        
    while (sizeAligned) {
        size_t mappedSize = SIZE_4KB;

        if (sizeAligned >= SIZE_1GB && IS_ALIGNED(virtAddrAligned, SIZE_1GB) && IS_ALIGNED(physAddrAligned, SIZE_1GB)) {
            pagingMap1gbPage(virtAddrAligned, physAddrAligned, flags);

            mappedSize = SIZE_1GB;

        } else if (sizeAligned >= SIZE_2MB && IS_ALIGNED(virtAddrAligned, SIZE_2MB) && IS_ALIGNED(physAddrAligned, SIZE_2MB)) {
            pagingMap2mbPage(virtAddrAligned, physAddrAligned, flags);

            mappedSize = SIZE_2MB;

        } else {
            pagingMap4kbPage(virtAddrAligned, physAddrAligned, flags);
        }

        sizeAligned -= mappedSize;
        virtAddrAligned += mappedSize;
        physAddrAligned += mappedSize;
    }
}


