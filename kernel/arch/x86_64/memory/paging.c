
/* For information on the PAT see Chapter 14.12, Volume 3 of Intel SDM.
The PAT is supported on all CPU that support 4-level paging, so I won't bother checking.

*/

#include "include/utils.h"
#include <stdint.h>

#include <arch/x86_64/memory/include/paging.h>
#include <arch/x86_64/memory/include/pagingUtils.h>
#include <arch/x86_64/include/specifics.h>
#include <arch/x86_64/cpu/include/cpuid.h>

#include <limine/include/limineRequests.h>

#include <include/assert.h>
#include <include/string.h>


#define MSR_IA_32_PAT 0x277

enum memTypesPat : uint64_t {
    MEM_TYPE_UNCACHEABLE = 0,
    MEM_TYPE_WRITE_COMBINING,
    MEM_TYPE_WRITE_THROUGH = 4,
    MEM_TYPE_WRITE_PROTECTED,
    MEM_TYPE_WRITE_BACK,
    MEM_TYPE_UNCACHED
};


[[gnu::aligned (SIZE_4KB)]] static uint64_t pml4[512] = {0};



static uint64_t patSetEntry(uint64_t pat, const uint32_t i, enum memTypesPat memType) {
    // Every entry is 3 bits followed by 5 reserved bits
    const uint64_t mask = 0x7ULL << (8 * i);
    pat = (pat & ~mask) | ((memType << (8 * i)) & mask);

    return pat;
}


void pagingInit(void) {
    ASSERT(liminePagingRequest.response);
    ASSERT(cpuidSupportsPat());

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

    // cr3Write(HHDM_TO_PHYS(&pml4));
}