
#include <stdint.h>
#include <stddef.h>
#include <arch/x86_64/cpu/include/gdt.h>
#include <arch/x86_64/cpu/include/idt.h>


typedef struct [[gnu::packed]] {
    uint16_t isr0;
    uint16_t kernelCs;
    uint8_t ist; // It's an offset into the IST in the TSS, if 0 the IST isn't used. Also there are 5 reserved bits
    uint8_t flags; // Gate type, 0, DPL(CPU privilege levels), and Present bit
    uint16_t isr1;
    uint32_t isr2;
    uint32_t reserved;

} idtEntry_t;

struct [[gnu::packed]] idtrStruct {
    uint16_t size;
    uint64_t offset;

};

extern void isrSetStubTable(void *stubTable);
extern void *isrStubTable[];

[[gnu::aligned (0x10)]] static idtEntry_t idt[IDT_ENTRIES] = {0};


static void idtSetEntry(const uint8_t i, const void *isrAddr, const uint8_t ist, const enum idtEntryFlags flags) {
    idt[i] = (idtEntry_t) {
        .isr0 = ((uintptr_t)isrAddr & UINT16_MAX),
        .kernelCs = KERNEL_CODE_SEG,
        .ist = ist,
        .flags = flags,
        .isr1 = ((uintptr_t)isrAddr >> UINT16_WIDTH) & UINT16_MAX,
        .isr2 = ((uintptr_t)isrAddr >> UINT32_WIDTH) & UINT32_MAX
    };
}


void idtInit(void) {
    isrSetStubTable(isrStubTable);
    
    // Set all exceptions
    for (uint32_t i = 0; i < 32; i++) {
        idtSetEntry(i, isrStubTable[i], 0, IDT_ENTRY_KERNEL_TRAP);
    }
    
    struct idtrStruct idtr = {
        .size = sizeof(idt) - 1,
        .offset = (uint64_t)&idt

    };

    asm volatile(
        "lidt %[x]"
        :
        : [x] "m" (idtr)
    );
}