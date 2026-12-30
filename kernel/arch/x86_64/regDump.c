
#include <stdint.h>
#include <graphics/print.h>


struct [[gnu::packed]] registersStackFrame {
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
    uint64_t rbp, rdi, rsi;
    uint64_t rdx, rcx, rbx, rax;
};


void __dumpRegisters(struct registersStackFrame *stackFrame) {
    // General purpose registers
    kPrintf("RAX: %#018llx  RBX: %#018llx  RCX: %#018llx   RDX: %#018llx\n",
        stackFrame->rax, stackFrame->rbx, stackFrame->rcx, stackFrame->rdx);

    kPrintf("RSI: %#018llx  RDI: %#018llx  R8:  %#018llx   R9:  %#018llx\n",
        stackFrame->rsi, stackFrame->rdi, stackFrame->r8, stackFrame->r9);

    kPrintf("R10: %#018llx  R11: %#018llx  R12: %#018llx\n",
        stackFrame->r10, stackFrame->r11, stackFrame->r12);
        
    kPrintf("R13: %#018llx  R14: %#018llx  R15: %#018llx",
        stackFrame->r13, stackFrame->r14, stackFrame->r15);
}
