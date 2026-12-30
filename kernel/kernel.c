
#include <limine/bootloader.h>

#include <x86_64/specifics.h>
#include <x86_64/cpu/gdt.h>
#include <x86_64/cpu/idt.h>
#include <x86_64/cpu/cpuid.h>
#include <x86_64/serial.h>
#include <x86_64/memory/paging.h>

#include <graphics/screen.h>
#include <graphics/print.h>

#include <memory/bumpAlloc.h>
#include <memory/memMap.h>
#include <memory/buddy.h>

#include <uacpi.h>

extern void sseInit(void);



[[gnu::section (".entry"), gnu::noreturn]] void kernelMain(void) {
    archDisableInterrupts();

    sseInit();

    bootloaderValidate();

    screenInit();
    screenDrawLogo();

    gdtInit();
    idtInit();
    cpuidInit();
    serialInit();
    
    archEnableInterrupts();
    
    kPrintf("\x1b[33mCPU\x1b[37m > %s\n", cpuidGetCpuBrandString());

    bumpAllocatorInit();
    memMapInit();
    memmapReclaimMem();
    buddyInit();
    pagingInit();

    kPrintf("\n>> Nothing to do. Halting!");
    archHalt();
}