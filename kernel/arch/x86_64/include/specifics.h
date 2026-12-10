
#pragma once


static inline void archEnableInterrupts(void) {
    asm volatile("sti" ::: "memory");
}

static inline void archDisableInterrupts(void) {
    asm volatile("cli" ::: "memory");
}

[[gnu::noreturn]] static inline void archHalt(void) {
    archDisableInterrupts();
    for (;;) asm volatile("hlt" ::: "memory");
}