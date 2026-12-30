
/* See Chapter 5, Volume 3 of Intel SDM, mainly Chapter 5.2 onwards.

For now only support for 4-level paging is being implemented.
I assume 2MB pages are supported.

pagingMap* functions assume they can work with 1GB pages, so don't call
them when they aren't supported

*/


#include <stdint.h>

#include <x86_64/cpu/cpuid.h>
#include <x86_64/memory/pageTables.h>
#include <x86_64/memory/pagingUtils.h>
#include <x86_64/specifics.h>
#include <memory/buddy.h>

#include <limine/bootloader.h>

#include <utils.h>
#include <string.h>

#define PTE_FLAG_MASK 0xF800'0000'0000'01FFULL
#define PTE_FLAG_MASK_HUGE 0xF800'0000'0000'11FFULL


extern uint64_t bootHhdmOffset;



// -- Page tables manipulation --



void *translateLinearAddr(const uintptr_t pml4, const uintptr_t linearAddr) {
    uintptr_t currentPml = pml4;
    size_t currentLevel = HIGHEST_PML_LEVEL;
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
    size_t currentLevel = HIGHEST_PML_LEVEL;

    for (; currentLevel && currentPml; currentLevel--) {
        uint64_t *selectedPte = (uint64_t *)HHDM_TO_VIRT(currentPml | getPteOffsetFromLinearAddr(virtAddr, currentLevel));
        uint64_t pte = *selectedPte;

        // If any entry is set as non-present it's invalid(not used)
        if (currentLevel > 1 && !(pte & PTE_FLAG_PRESENT)) {
            const uintptr_t newPml = (uintptr_t)buddyAllocPage(0);
            if (UNLIKELY(!newPml)) return;

            memset((void *)HHDM_TO_VIRT(newPml), 0, MEM_PAGE_SIZE);

            // PTE now needs to reference the new page table
            *selectedPte = (newPml & PTE_PHYS_MASK) | (flags & 0x8000'0000'0000'003FULL) | PTE_FLAG_PRESENT;
            currentPml = newPml;

            continue;
        }

        // Check if PDPTE/Page-Directory entry references a 1GB/2MB page
        if ((currentLevel == 3 || currentLevel == 2) && (pte & PTE_FLAG_PAGE_SIZE)) return;

        currentPml = getPtePhysAddr(pte);

        if (currentLevel != 1) continue;

        // Yyyoooo so we can map a page?!?!
        pte = (physAddr & 0x000F'FFFF'FFFF'F000ULL) | (flags & PTE_FLAG_MASK) | PTE_FLAG_PRESENT;
        *selectedPte = pte;

        if ((cr3Read() & PTE_PHYS_MASK) == pml4) tlbFlush(virtAddr);
        return;
    }
}


void pagingMap2mbPage(const uintptr_t pml4, const uintptr_t virtAddr, const uintptr_t physAddr, const uint64_t flags) {
    uintptr_t currentPml = pml4;
    size_t currentLevel = HIGHEST_PML_LEVEL;

    for (; currentLevel >= 2 && currentPml; currentLevel--) {
        uint64_t *selectedPte = (uint64_t *)HHDM_TO_VIRT(currentPml | getPteOffsetFromLinearAddr(virtAddr, currentLevel));
        uint64_t pte = *selectedPte;

        if (currentLevel > 2 && !(pte & PTE_FLAG_PRESENT)) {
            const uintptr_t newPml = (uintptr_t)buddyAllocPage(0);
            if (UNLIKELY(!newPml)) return;

            memset((void *)HHDM_TO_VIRT(newPml), 0, MEM_PAGE_SIZE);

            *selectedPte = (newPml & PTE_PHYS_MASK) | (flags & 0x8000'0000'0000'003FULL) | PTE_FLAG_PRESENT;
            currentPml = newPml;

            continue;
        }

        if (currentLevel == 3 && (pte & PTE_FLAG_PAGE_SIZE)) return;

        currentPml = getPtePhysAddr(pte);

        if (currentLevel != 2) continue;

        pte = (physAddr & 0x000F'FFFF'FFE0'0000ULL) | (flags & PTE_FLAG_MASK_HUGE) | PTE_FLAG_PRESENT | PTE_FLAG_PAGE_SIZE;
        *selectedPte = pte;

        if ((cr3Read() & PTE_PHYS_MASK) == pml4) tlbFlush(virtAddr);
        return;
    }
}


void pagingMap1gbPage(const uintptr_t pml4, const uintptr_t virtAddr, const uintptr_t physAddr, const uint64_t flags) {
    uintptr_t currentPml = pml4;
    size_t currentLevel = HIGHEST_PML_LEVEL;

    for (; currentLevel >= 3 && currentPml; currentLevel--) {
        uint64_t *selectedPte = (uint64_t *)HHDM_TO_VIRT(currentPml | getPteOffsetFromLinearAddr(virtAddr, currentLevel));
        uint64_t pte = *selectedPte;

        if (currentLevel > 3 && !(pte & PTE_FLAG_PRESENT)) {
            const uintptr_t newPml = (uintptr_t)buddyAllocPage(0);
            if (UNLIKELY(!newPml)) return;

            memset((void *)HHDM_TO_VIRT(newPml), 0, MEM_PAGE_SIZE);

            *selectedPte = (newPml & PTE_PHYS_MASK) | (flags & 0x8000'0000'0000'003FULL) | PTE_FLAG_PRESENT;
            currentPml = newPml;

            continue;
        }

        currentPml = getPtePhysAddr(pte);

        if (currentLevel != 3) continue;

        pte = (physAddr & 0x000F'FFFF'C000'0000ULL) | (flags & PTE_FLAG_MASK_HUGE) | PTE_FLAG_PRESENT | PTE_FLAG_PAGE_SIZE;
        *selectedPte = pte;

        if ((cr3Read() & PTE_PHYS_MASK) == pml4) tlbFlush(virtAddr);
        return;
    }
}


// void pagingUnmapPage(const uintptr_t virtAddr) {
//     uint64_t *currentPml = getHighestPml();
//     size_t currentLevel = HIGHEST_PML_LEVEL;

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
    uintptr_t virt = ALIGN_DOWN(virtAddr, MEM_PAGE_SIZE);
    uintptr_t base = ALIGN_DOWN(baseAddr, MEM_PAGE_SIZE);
    size_t size = ALIGN_UP(regionSize + (virtAddr - virt), MEM_PAGE_SIZE);
    
    const bool supports1gbPages = cpuidSupports1gbPages();
    
    while (size) {
        uintptr_t currPml = pml4;

        for (size_t currLevel = HIGHEST_PML_LEVEL; currLevel; currLevel--) {
            uint64_t *selectedPte = (uint64_t *)HHDM_TO_VIRT(currPml | getPteOffsetFromLinearAddr(virt, currLevel));
            uint64_t pte = *selectedPte;

            const bool isPtePresent = pte & PTE_FLAG_PRESENT;
            const bool isPageTable = currLevel > 1 && isPtePresent && !(pte & PTE_FLAG_PAGE_SIZE);
    
            size_t mappingSize = SIZE_4KB;
            uint64_t pteAddrMask = PTE_PHYS_MASK;
            uint64_t levelFlags = (flags & PTE_FLAG_MASK) | PTE_FLAG_PRESENT;
    
            if (currLevel == 3) {
                mappingSize = SIZE_1GB;
                pteAddrMask = 0x000F'FFFF'C000'0000ULL;
                levelFlags = (flags & PTE_FLAG_MASK_HUGE) | (PTE_FLAG_PRESENT | PTE_FLAG_PAGE_SIZE);
                
            } else if (currLevel == 2) {
                mappingSize = SIZE_2MB;
                pteAddrMask = 0x000F'FFFF'FFE0'0000ULL;
                levelFlags = (flags & PTE_FLAG_MASK_HUGE) | (PTE_FLAG_PRESENT | PTE_FLAG_PAGE_SIZE);
            }
    
            // See if mapping can be done, while not overriding anything
            // Vewy not pretty if statement
            if (((currLevel == 3 && supports1gbPages) || (currLevel < 3)) && !isPageTable
                    && size >= mappingSize && IS_ALIGNED(virt, mappingSize) && IS_ALIGNED(base, mappingSize)) {
                const uint64_t newPte = (base & pteAddrMask) | levelFlags;

                // Don't override stuff that was already mapped
                if (!isPtePresent) {
                    *selectedPte = newPte;
                    // I don't think I need to flush the TLB when not-present PTEs are mapped

                } else if ((newPte ^ pte) & ~(PTE_FLAG_ACCESSED | PTE_FLAG_DIRTY)) {
                    return;
                }

                virt += mappingSize;
                base += mappingSize;
                size -= mappingSize;

                break; // Yep, back to the top
            }

            // Skip a PTE that maps a physical page
            if (!isPageTable && isPtePresent) return;

            /* Since I know I want to move this if statement before checking if mapping is possible:
               more checks would be needed to avoid not mapping a region that could be mapped.
               Essentially don't write more ifs, thanks */
            if (!isPtePresent) {
                const uintptr_t newPml = (uintptr_t)buddyAllocPage(0);
                if (UNLIKELY(!newPml)) return;

                memset((void *)HHDM_TO_VIRT(newPml), 0, MEM_PAGE_SIZE);

                const uint64_t newPte = (newPml & PTE_PHYS_MASK) | (flags & 0x8000'0000'0000'003FULL) | PTE_FLAG_PRESENT;
                *selectedPte = newPte;

                pte = newPte;
            }

            currPml = getPtePhysAddr(pte);
        }
    }
}

