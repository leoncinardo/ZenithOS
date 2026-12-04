
#include <stdint.h>
#include <stddef.h>
#include <limine.h>
#include <limine/include/limineRequests.h>

#include <arch/x86_64/cpu/include/gdt.h>
#include <arch/x86_64/cpu/include/idt.h>
#include <arch/x86_64/cpu/include/cpuid.h>

#include <drivers/include/serial.h>

#include <graphics/include/screen.h>
#include <graphics/include/print.h>

#include <memory/include/memMap.h>
#include <memory/include/buddy.h>

extern void sseInit(void);


[[gnu::noreturn]] static void halt() {
    asm volatile("cli");
    for (;;) asm volatile("hlt");
}


[[gnu::section (".entry"), gnu::noreturn]] void kernelMain(void) {
    asm volatile("cli");

    // If Limine revisions don't match we have quite a problem
    if (LIMINE_BASE_REVISION_SUPPORTED(limineBaseRevision) == false) halt();

    sseInit();
    gdtInit();
    idtInit();
    asm volatile("sti");

    serialInit();

    if (screenInit()) halt();
    screenDrawLogo();

    if (cpuidInit()) kPrintf(KLOG_ERROR "CPUID not supported!\n");
    // if (cpuidIsHypervisor()) kPrintf("Running on %s virtual machine\n", cpuidGetHypervisorString());
    kPrintf("\x1b[33mCPU\x1b[37m > %s\n", cpuidGetCpuBrandString());

    memMapInit();
    // memMapPrint();
    buddyInit();

    kPrintf("\n>> Nothing to do. Halting!");
    halt();
}