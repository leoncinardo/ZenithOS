
// *Note: it's probably needed to add other entries to the gdt for defining memory section with different privilegies, other than
// those I already put, eg: kernel data read-only

#include <stdint.h>
#include <stddef.h>
#include <arch/x86_64/cpu/include/gdt.h>


typedef struct [[gnu::packed]] gdtEntryStruct {
    uint16_t limit0;
    uint32_t base0: 24;
    uint8_t access;
    uint8_t limit1: 4;
    uint8_t flags: 4;
    uint64_t base1: 40;
    uint32_t reserved;
	
} gdtEntry_t;

struct [[gnu::packed]] gdtrStruct {
    uint16_t size;
    uint64_t offset;

};

[[gnu::aligned (0x10)]] static gdtEntry_t gdt[GDT_ENTRIES];
extern void gdtLoad(struct gdtrStruct *gdtr);


static void gdtSetEntry(const uint8_t i, const uint64_t base, const uint32_t limit, const uint8_t access, const uint8_t flags) {
    if (i > GDT_ENTRIES - 1) return;

    gdt[i] = (struct gdtEntryStruct) {
        .access = access,
        .flags = flags
        // all other fields are set to 0 automatically
    };

    // For non-system seg descriptors base and limit values are ignored
    if (!base && !limit) return;

    gdt[i] = (struct gdtEntryStruct) {
        .limit0 = (uint16_t)(limit & UINT16_MAX),
        .limit1 = (uint8_t)((limit >> UINT16_WIDTH) & 0xF),
        .base0 = (uint32_t)(base & 0xFFFFFF),
        .base1 = (base >> 24) & 0xFFFFFFFFFF
    };
}


void gdtInit(void) {
    gdtSetEntry(0, 0, 0, 0, 0); // Null desc
    gdtSetEntry(1, 0, 0, 0x9A, 0xA); // Kernel code
    gdtSetEntry(2, 0, 0, 0x92, 0xC); // Kernel data
    gdtSetEntry(3, 0, 0, 0xFA, 0xA); // User code
    gdtSetEntry(4, 0, 0, 0xF2, 0xC); // User data
    // gdtSetEntry(5, , , 0x89, 0); // TSS
    
    // Tell the CPU where the table is and reload segment registers
    struct gdtrStruct gdtr = {
        .size = (uint16_t)sizeof(gdt) - 1,
        .offset = (uint64_t)&gdt
    };
    
    gdtLoad(&gdtr);
}