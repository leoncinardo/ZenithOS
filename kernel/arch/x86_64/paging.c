
/* See Chapter 5, Volume 3 of Intel SDM, mainly Chapter 5.2 onwards.

* Notes:
For now only support for 4-level paging is being implemented, so:
 - cr3 holds the address of PML4 table, from bit 12 to bit 51
 - Process Context Identifiers(PCIDE) are not supported for now
*/


#include <stdint.h>
#include <arch/x86_64/include/paging.h>
#include <memory/include/buddy.h>

extern const uint64_t K_MEMORY_START_PTR[];
extern const uint64_t K_MEMORY_END_PTR[];



typedef struct [[gnu::packed, gnu::aligned (MEM_PAGE_SIZE)]] {
    uint64_t entries[512];

} pageTable_t;


static inline void cr3Load(const uint64_t value) {
    asm volatile(
        "mov cr3, %[x]"
        :
        : [x] "r" (value)
        : "memory"
    );
}


uint64_t getKernelSize(void) {
    return (uint64_t)&K_MEMORY_END_PTR - (uint64_t)&K_MEMORY_START_PTR;
}


static inline uint64_t physAddrFromPte(const uint64_t pte) {
    return pte & 0x000FFFFFFFFFF000ULL;
}


static uint64_t getPhysFromLinear(uint64_t physAddr) {

}


int virtMemInit(void) {
    

    return 0;
}