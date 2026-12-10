
#include <stdint.h>
#include <include/assert.h>
#include <arch/x86_64/include/regDump.h>
#include <graphics/include/print.h>


extern void dumpRegisters(void);


void __assert(const char *cond, const char *file, uint32_t line) {
    asm volatile("cli");

    kPrintf("\n\n\x1b[31m -- // KERNEL PANIC \\\\ --\x1b[37m\n");
    kPrintf("\x1b[31mASSERT:\x1b[37m condition \"%s\" failed\nLocation: %s, line %u\n\n", cond, file, line);

    dumpRegisters();

    for (;;) asm volatile("hlt");
}