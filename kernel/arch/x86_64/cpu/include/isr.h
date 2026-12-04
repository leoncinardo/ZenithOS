
#pragma once

#include <stdint.h>

typedef struct [[gnu::packed]] {
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
    uint64_t rbp, rdi, rsi;
    uint64_t rdx, rcx, rbx, rax;
    uint64_t flags;

    uint64_t intIndex;
    uint64_t errorCode;

    // Stuff pushed by the CPU
    uint64_t rip;
    uint64_t cs; // Padded with 0s
    uint64_t cpuFlags;
    uint64_t rsp;
    uint64_t ss;

} intStackFrameException_t;


[[gnu::naked]] void isrExceptionHandler(intStackFrameException_t* stackFrame);