
#include <stdint.h>
#include <stddef.h>
#include <arch/x86_64/cpu/include/isr.h>
#include <graphics/include/print.h>


static const char *isrExceptionsNames[] = {
    "[#DE] Division by 0",
    "[#DB] Debug",
    "Non-maskable interrupt",
    "[#BP] Breakpoint",
    "[#OF] Overflow",
    "[#BR] Bound range exceeded",
    "[#UD] Invalid opcode",
    "[#NM] Device not available",
    "[#DF] Double fault",
    "Coprocessor segment overrun",
    "[#TS] Invalid TSS",
    "[#NP] Segment not present",
    "[#SS] Stack-segment fault",
    "[#GP] General protection fault",
    "[#PF] Page fault",
    "Reserved exception",
    "[#MF] x87 floating-point exception",
    "[#AC] Alignment check",
    "[#MC] Machine check",
    "[#XM/#XF] SIMD floating-point exception",
    "[#VE] Virtualization exception",
    "[#CP] Control protection exception",
    "Reserved exception",
    "Reserved exception",
    "Reserved exception",
    "Reserved exception",
    "Reserved exception",
    "Reserved exception",
    "[#HV] Hypervisor injection exception",
    "[#VC] VMM communication exception",
    "[#SX] Security exception",
    "Reserved exception"
};


[[gnu::naked]] void isrExceptionHandler(intStackFrameException_t *stackFrame) {
    kPrintf("\n\x1b[31m%s\x1b[37m\n", isrExceptionsNames[stackFrame->intIndex]);
    kPrintf("Index: %u  Error code: %u\n\n", stackFrame->intIndex, stackFrame->errorCode);
    kPrintf("RIP: %#018x  CS:  %#018x  RFL: %#018x\n", stackFrame->rip, stackFrame->cs, stackFrame->cpuFlags);
    kPrintf("RBP: %#018x  RSP: %#018x  SS:  %#018x\n\n", stackFrame->rbp, stackFrame->rsp, stackFrame->ss);

    // General purpose registers
    kPrintf("RAX: %#018x  RBX: %#018x  RCX: %#018x   RDX: %#018x\n", stackFrame->rax, stackFrame->rbx, stackFrame->rcx, stackFrame->rdx);
    kPrintf("RSI: %#018x  RDI: %#018x  R8:  %#018x   R9:  %#018x\n", stackFrame->rsi, stackFrame->rdi, stackFrame->r8, stackFrame->r9);
    kPrintf("R10: %#018x  R11: %#018x  R12: %#018x\n", stackFrame->r10, stackFrame->r11, stackFrame->r12);
    kPrintf("R13: %#018x  R14: %#018x  R15: %#018x", stackFrame->r13, stackFrame->r14, stackFrame->r15);

    asm volatile("cli");
    for (;;) asm volatile("hlt");
}
