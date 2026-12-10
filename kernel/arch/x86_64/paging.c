
/* See Chapter 5, Volume 3 of Intel SDM, mainly Chapter 5.2 onwards.

* Notes:
For now only support for 4-level paging is being implemented, so:
 - cr3 holds the address of PML4 table, from bit 12 to bit 51
 - Process Context Identifiers(PCIDE) are not supported for now
*/


#include <stdint.h>
#include <arch/x86_64/include/paging.h>
#include <memory/include/buddy.h>

// extern const uint64_t K_MEMORY_START_PTR[];
// extern const uint64_t K_MEMORY_END_PTR[];
extern uint64_t hhdmOffset;



typedef struct [[gnu::packed, gnu::aligned (MEM_PAGE_SIZE)]] {
    uint64_t entries[512];

} pageTable_t;


static inline void *hhdmToVirt(uint64_t address) {
    return (void *)(address + hhdmOffset);
}

static inline uint64_t hhdmToPhys(void *address) {
    return (uint64_t)address - hhdmOffset;
}


static inline void cr3Load(const uint64_t value) {
    asm volatile(
        "mov cr3, %[x]"
        :
        : [x] "r" (value)
        : "memory"
    );
}

static inline uint64_t cr3Read(void) {
    uint64_t cr3;

    asm volatile(
        "mov %[x], cr3"
        : [x] "+r" (cr3)
        :
    );

    return cr3;
}


static inline uint64_t getPtiLevel(const uint64_t linearAddr, const uint32_t level) {
    return linearAddr & (0x1FF000ULL << (9 * level)); 
}

static inline bool checkPteFlag(const uint64_t pte, const uint64_t flag) {
    return pte & (1 << flag);
}

static inline uint64_t physAddrFromPte(const uint64_t pte) {
    return pte & 0x000FFFFFFFFFF000ULL;
}


static void *physFromLinear(void *virt) {
    const uint64_t cr3 = cr3Read();
    uint64_t linearAddr = (uint64_t)virt;

    // PML4
    pageTable_t *currentPt = (pageTable_t *)cr3;
    uint64_t pti = getPtiLevel(linearAddr, 4);
    uint64_t pte = currentPt->entries[pti];

    if (!checkPteFlag(pte, PTE_FLAG_PRESENT)) return NULL;
    
    // PDPT and page directory
    for (uint32_t i = 3; i > 1; i--) {
        currentPt = (pageTable_t *)hhdmToVirt(physAddrFromPte(pte));
        pti = getPtiLevel(linearAddr, i);
        pte = currentPt->entries[pti];
    
        if (!checkPteFlag(pte, PTE_FLAG_PRESENT)) return NULL;
        // if (!checkPteFlag(pte, PTE_FLAG_PAT)) continue;

        // return 
    }

    // page table
    currentPt = (pageTable_t *)hhdmToVirt(physAddrFromPte(pte));
    pti = getPtiLevel(linearAddr, 0);
    pte = currentPt->entries[pti];
    
    if (!checkPteFlag(pte, PTE_FLAG_PRESENT)) return NULL;

    return (void *)(physAddrFromPte(pte) | (linearAddr & 0xFFFULL));
}


int virtMemInit(void) {
    

    return 0;
}