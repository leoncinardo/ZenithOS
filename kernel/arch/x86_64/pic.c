
#include <stdint.h>
#include <arch/x86_64/include/pic.h>
#include <arch/x86_64/include/ioPorts.h>


// Limine already masked all IRQs
void picDisable(void) {
    // Init PICs
    ioPortWrite8(PIC_MASTER_COMMAND, 0x11);
    ioPortWrite8(PIC_SLAVE_COMMAND, 0x11);

    // Map IRQ 0 to 15
    ioPortWrite8(PIC_MASTER_DATA, 0x20);
    ioPortWrite8(PIC_SLAVE_COMMAND, 0x28);

    // IRQ line 2 connects the PICs
    ioPortWrite8(PIC_MASTER_COMMAND, 0x4);
    ioPortWrite8(PIC_SLAVE_COMMAND, 0x2);

    // Enable 80x86 mode
    ioPortWrite8(PIC_MASTER_COMMAND, 0x1);
    ioPortWrite8(PIC_SLAVE_COMMAND, 0x1);

    // Mask every interrupt
    ioPortWrite8(PIC_MASTER_DATA, 0xFF);
    ioPortWrite8(PIC_SLAVE_DATA, 0xFF);
}