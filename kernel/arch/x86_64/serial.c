
#include <stdint.h>
#include <arch/x86_64/include/ioPorts.h>
#include <arch/x86_64/include/serial.h>


uint8_t serialRead(void) {
    while (!(ioPortRead8(COM1 + 5) & 1));

    return ioPortRead8(COM1);
}

void serialWrite(uint8_t c) {
    while (!(ioPortRead8(COM1 + 5) & 0x20));

    ioPortWrite8(COM1, c);
}

int serialInit(void) {
    ioPortWrite8(COM1 + 1, 0x0); // Disable interrupts

    // Set baud rate divisor
    ioPortWrite8(COM1 + 3, 0x80); // Set DLAB bit in Line Control Register
    ioPortWrite8(COM1, 0x3); // Divisor low
    ioPortWrite8(COM1 + 1, 0x0); // Divisor high
    ioPortWrite8(COM1 + 3, 0x3); // Configure Line Control Register(clear DLAB, 8 bits, 1 stop bit)

    ioPortWrite8(COM1 + 2, 0xC7); // Enable FIFO, clear them, with 14-byte threshold
    ioPortWrite8(COM1 + 4, 0xB); // Configure Modem Control Register(IRQs enabled, DTR and RST set)
    ioPortWrite8(COM1 + 4, 0x1E); // Set loopback mode and test serial chip(DTR cleared)

    // Test serial chip
    ioPortWrite8(COM1, 0xAE);
    if (ioPortRead8(COM1) != 0xAE) return 1;

    // If not faulty set chip to normal state
    ioPortWrite8(COM1 + 4, 0xF);
    return 0;
}