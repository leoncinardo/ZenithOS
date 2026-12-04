
#pragma once

#include <stdint.h>

uint64_t getHhdmOffset(void);
uint64_t getHighestMemAddr(void);
uint64_t getTotalMem(void);

void memMapPrint(void);
int memMapInit(void);
