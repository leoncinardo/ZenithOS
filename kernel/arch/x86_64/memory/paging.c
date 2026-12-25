
/* For information on the PAT see Chapter 14.12, Volume 3 of Intel SDM.

Virtual mem layout of higher half:
| Start            | End(excluded)    | size      | what it is
|------------------|------------------|-----------|--------------------
| FFFF800000000000 | FFFFC00000000000 | 64 TiB    | direct memory map
| FFFFC00000000000 | FFFFC18000000000 | 1.5 TiB   | gap
| FFFFC18000000000 | FFFFE18000000000 | 32 TiB    | valloc
| FFFFC18000000000 | FFFFFFFF80000000 | 30.49 TiB | gap
| FFFFFFFF80000000 | FFFFFFFFFFA00000 | 2 GiB     | kernel and the rest is gap

*/


#include "include/utils.h"
#include <stdint.h>

#include <limine/include/limineRequests.h>

#include <arch/x86_64/memory/include/paging.h>
#include <arch/x86_64/memory/include/pageTables.h>
#include <arch/x86_64/memory/include/pagingUtils.h>
#include <arch/x86_64/include/specifics.h>
#include <arch/x86_64/cpu/include/cpuid.h>

#include <memory/include/memMap.h>
#include <memory/include/buddy.h>

#include <include/assert.h>
#include <include/string.h>
#include <include/kernelSymbols.h>

#include <graphics/include/print.h>



enum memTypesPat : uint64_t {
    MEM_TYPE_UNCACHEABLE = 0,
    MEM_TYPE_WRITE_COMBINING,
    MEM_TYPE_WRITE_THROUGH = 4,
    MEM_TYPE_WRITE_PROTECTED,
    MEM_TYPE_WRITE_BACK,
    MEM_TYPE_UNCACHED
};


extern uint64_t bootHhdmOffset;
extern struct limine_framebuffer *framebuffer;

[[gnu::aligned (SIZE_4KB)]] static uint64_t pml4[512] = {0};



static uint64_t patSetEntry(uint64_t pat, const uint32_t i, enum memTypesPat memType) {
    // Every entry is 3 bits followed by 5 reserved bits
    const uint64_t mask = 0x7ULL << (UINT8_WIDTH * i);
    pat = (pat & ~mask) | ((memType << (UINT8_WIDTH * i)) & mask);

    return pat;
}


void pagingInit(void) {
    ASSERT(liminePagingRequest.response);
    ASSERT(liminePagingRequest.response->mode == LIMINE_PAGING_MODE_X86_64_4LVL);
    ASSERT(limineExecAddrRequest.response);
    ASSERT(cpuidSupportsPat());
    ASSERT(bootHhdmOffset == HHDM_OFFSET); // TODO: implement stuff to remove this check

    /* PAT setup(as Linux does)
       The reason for this layout is that when the PAT bit is unusable only the
       first 4 entries are selectable with PCD and PWT */
    uint64_t pat = msrRead(MSR_IA_32_PAT);

    // Yeah it's not very pretty and I don't care
    pat = patSetEntry(pat, 0, MEM_TYPE_WRITE_BACK);
    pat = patSetEntry(pat, 1, MEM_TYPE_WRITE_COMBINING);
    pat = patSetEntry(pat, 2, MEM_TYPE_UNCACHED);
    pat = patSetEntry(pat, 3, MEM_TYPE_UNCACHEABLE);
    pat = patSetEntry(pat, 4, MEM_TYPE_WRITE_BACK);
    pat = patSetEntry(pat, 5, MEM_TYPE_WRITE_PROTECTED);
    pat = patSetEntry(pat, 6, MEM_TYPE_UNCACHED);
    pat = patSetEntry(pat, 7, MEM_TYPE_WRITE_THROUGH);

    msrWrite(MSR_IA_32_PAT, pat);

    // PML4 is already allocated
    const uintptr_t kPhysBase = limineExecAddrRequest.response->physical_base;
    const uintptr_t kVirtBase = limineExecAddrRequest.response->virtual_base;
    
    const uintptr_t pml4Phys = (uintptr_t)&pml4 - kVirtBase + kPhysBase;
    
    // Map all memory to the start of higher half
    struct limine_memmap_entry **memmapEntries = limineMemmapRequest.response->entries;
    for (size_t i = 0; i < limineMemmapRequest.response->entry_count; i++) {
        const uint64_t entryType = memmapEntries[i]->type;
        
        if (entryType == LIMINE_MEMMAP_BAD_MEMORY ||
            entryType == LIMINE_MEMMAP_RESERVED) continue;
            
        const uintptr_t entryBase = ALIGN_DOWN(memmapEntries[i]->base, MEM_PAGE_SIZE);
        pagingMapRange(pml4Phys, HHDM_OFFSET + entryBase, entryBase, memmapEntries[i]->length, (PTE_FLAG_WRITABLE));
    }

    /* The kernel is mapped to base address 0xFFFFFFFF80000000, which is inside the region
       mapped by the last PML4E till the end, so the kernel has 2GB of virtual space to sit on.
       Maybe by parsing ELF headers I can map all sections next to each other. */ 
    pagingMapRange(pml4Phys, 0xFFFF'FFFF'8000'0000ULL, kPhysBase, (uintptr_t)K_MEMORY_END - (uintptr_t)K_MEMORY_START, PTE_FLAG_WRITABLE);
    
    // Map framebuffer
    pagingMapRange(pml4Phys, HHDM_TO_VIRT((uintptr_t)framebuffer->address - bootHhdmOffset),
                   (uintptr_t)framebuffer->address - bootHhdmOffset, framebuffer->height * framebuffer->pitch,
                   (PTE_FLAG_WRITABLE | PTE_FLAG_PWT));

    cr3Write(pml4Phys);

    kPrintf(KLOG_INFO "4-level paging initialized!\n");
}