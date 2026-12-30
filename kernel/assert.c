
#include <stdint.h>
#include <assert.h>
#include <x86_64/specifics.h>
#include <graphics/print.h>


extern void dumpRegisters(void);


void __assert(const char *cond, const char *file, uint32_t line) {
    archDisableInterrupts();

    kPrintf("\n\n\x1b[31m -- // KERNEL PANIC \\\\ --\n");
    kPrintf("ASSERT:\x1b[37m condition \"%s\" failed\nLocation: %s, line %u\n\n", cond, file, line);

    dumpRegisters();

    archHalt();
}