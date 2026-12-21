
#pragma once

#include <stdint.h>
#include <include/utils.h>

#define PTE_PHYS_MASK 0x000F'FFFF'FFFF'F000ULL



// -- Helper functions --



static inline uint64_t cr3Read(void) {
    uint64_t cr3;
    
    asm volatile(
        "mov %[x], cr3"
        : [x] "+r" (cr3)
        :
    );
    
    return cr3;
}

static inline void cr3Write(const uint64_t value) {
    asm volatile(
        "mov cr3, %[x]"
        :
        : [x] "r" (value)
        : "memory"
    );
}

static inline void tlbFlush(const uintptr_t virtAddr) {
    asm volatile(
        "invlpg [%[x]]"
        :
        : [x] "r" (virtAddr)
        : "memory"
    );
}

// To be updated when 5-level paging support is implemented
static inline uint64_t *getHighestPml(void) {
    return (uint64_t *)cr3Read();
}


static inline uint64_t getHighestPageMapLevel(void) {
    return 4;
}


static inline uint64_t getPteOffsetFromLinearAddr(const uint64_t linearAddr, const uint32_t level) {
    // *NOTE: assuming level >= 1 and level <= 4
    return (linearAddr >> (9 * level)) & 0x0000'0000'0000'0FF8ULL; 
}


static inline uint64_t getPtePhysAddr(const uint64_t pte) {
    return pte & PTE_PHYS_MASK;
}