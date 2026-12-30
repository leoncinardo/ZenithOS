
#pragma once

#include <stdint.h>


static inline uint8_t ioPortRead8(const uint16_t port) {
    uint8_t input;

    asm volatile(
        "in %0, %w1"
        : "=a" (input)
        : "Nd" (port)
    );

    return input;
}

static inline uint16_t ioPortRead16(const uint16_t port) {
	uint16_t input;

	asm volatile(
        "in %0, %w1"
        : "=a" (input)
        : "Nd" (port)
    );

	return input;
}

static inline uint16_t ioPortRead32(const uint16_t port) {
	uint32_t input;

	asm volatile(
        "in %0, %w1"
        : "=a" (input)
        : "Nd" (port)
    );

	return input;
}

static inline void ioPortWrite8(const uint16_t port, const uint8_t byte) {
    asm volatile(
        "out %w1, %b0"
        :
        : "a" (byte), "Nd" (port)
    );
}

static inline void ioPortWrite16(const uint16_t port, const uint16_t word) {
    asm volatile(
        "out %w1, %w0"
        :
        : "a" (word), "Nd" (port)
    );
}

static inline void ioPortWrite32(const uint16_t port, const uint16_t word) {
    asm volatile(
        "out %w1, %k0"
        :
        : "a" (word), "Nd" (port)
    );
}

static inline void ioWait(void) {
    ioPortWrite8(0x80, 0);
}
