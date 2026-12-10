
#pragma once

#include <stdint.h>


struct [[gnu::packed]] registersStackFrame {
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
    uint64_t rbp, rdi, rsi;
    uint64_t rdx, rcx, rbx, rax;
    uint64_t flags;
};


[[gnu::naked]] void __panicHandler(struct registersStackFrame *stackFrame);