
#include <x86_64/apic.h>
#include <x86_64/pic.h>


void lapicInit(void) {
    // First let's disable 8259 PIC
    picDisable();
    
    // TODO: continue
}