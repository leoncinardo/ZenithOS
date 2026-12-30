
#pragma once

#include <stdint.h>


#define MSR_IA_32_PAT 0x277


static inline void archEnableInterrupts(void) {
    asm volatile("sti" ::: "memory");
}

static inline void archDisableInterrupts(void) {
    asm volatile("cli" ::: "memory");
}

[[gnu::noreturn]] static inline void archHalt(void) {
    archDisableInterrupts();
    for (;;) asm volatile("hlt" ::: "memory");
}

static inline uint64_t msrRead(const uint32_t msr) {
    uint32_t high, low;

    asm volatile(
        "rdmsr"
        : "=a"(low), "=d"(high)
        : "c" (msr)
        : "memory"
    );

    return ((uint64_t)high << UINT32_WIDTH) | low;
}

static inline void msrWrite(const uint32_t msr, uint64_t value) {
    uint32_t low = value & 0xFFFF'FFFF;
    uint32_t high = value >> UINT32_WIDTH;

    asm volatile(
        "wrmsr"
        : 
        : "a"(low), "d"(high), "c" (msr)
        : "memory"
    );
}