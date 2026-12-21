
#include <limine.h>
#include <limine/include/limineRequests.h>

#include <arch/x86_64/include/specifics.h>
#include <arch/x86_64/include/serial.h>
#include <arch/x86_64/memory/include/paging.h>
#include <arch/x86_64/cpu/include/gdt.h>
#include <arch/x86_64/cpu/include/idt.h>
#include <arch/x86_64/cpu/include/cpuid.h>

#include <graphics/include/screen.h>
#include <graphics/include/print.h>

#include <memory/include/memMap.h>
#include <memory/include/buddy.h>

extern void sseInit(void);



[[gnu::section (".entry"), gnu::noreturn]] void kernelMain(void) {
    archDisableInterrupts();

    // If Limine revisions don't match we have quite a problem
    if (LIMINE_BASE_REVISION_SUPPORTED(limineBaseRevision) == false) archHalt();

    sseInit();
    gdtInit();
    idtInit();
    serialInit();

    archEnableInterrupts();

    screenInit();
    screenDrawLogo();

    cpuidInit();
    kPrintf("\x1b[33mCPU\x1b[37m > %s\n", cpuidGetCpuBrandString());

    memMapInit();
    buddyInit();
    pagingInit();

    kPrintf("\n>> Nothing to do. Halting!");
    archHalt();
}