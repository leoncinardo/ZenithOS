
#pragma once

#include <stdint.h>

uint64_t getHhdmOffset(void);
uintptr_t getHighestMemAddr(void);
uint64_t getTotalMem(void);

void memMapPrint(void);
void memMapInit(void);
