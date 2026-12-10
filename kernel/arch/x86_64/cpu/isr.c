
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
    kPrintf("\n\n\x1b[31m -- // KERNEL PANIC \\\\ --\x1b[37m\n");
    kPrintf("\x1b[31m%s\x1b[37m\n", isrExceptionsNames[stackFrame->intIndex]);

    kPrintf("Index: %llu  Error code: %llu\n\n",
        stackFrame->intIndex, stackFrame->errorCode);

    kPrintf("RIP: %#018llx  CS:  %#018llx  RFL: %#018llx\n",
        stackFrame->rip, stackFrame->cs, stackFrame->cpuFlags);

    kPrintf("RBP: %#018llx  RSP: %#018llx  SS:  %#018llx\n\n",
        stackFrame->rbp, stackFrame->rsp, stackFrame->ss);

    // General purpose registers
    kPrintf("RAX: %#018llx  RBX: %#018llx  RCX: %#018llx   RDX: %#018llx\n",
        stackFrame->rax, stackFrame->rbx, stackFrame->rcx, stackFrame->rdx);

    kPrintf("RSI: %#018llx  RDI: %#018llx  R8:  %#018llx   R9:  %#018llx\n",
        stackFrame->rsi, stackFrame->rdi, stackFrame->r8, stackFrame->r9);

    kPrintf("R10: %#018llx  R11: %#018llx  R12: %#018llx\n",
        stackFrame->r10, stackFrame->r11, stackFrame->r12);

    kPrintf("R13: %#018llx  R14: %#018llx  R15: %#018llx",
        stackFrame->r13, stackFrame->r14, stackFrame->r15);

    asm volatile("cli");
    for (;;) asm volatile("hlt");
}
