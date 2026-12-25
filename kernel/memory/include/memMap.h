
#pragma once

#include <stdint.h>

uintptr_t getHighestMemAddr(void);
uint64_t getTotalMem(void);

void memMapPrint(void);
void memMapInit(void);
