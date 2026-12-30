
#pragma once

#include <stdint.h>
#include <stddef.h>

extern uintptr_t bumpRegionBase;
extern uintptr_t bumpLastUsedAddr;

void *bumpAlloc(const size_t size, const size_t align);
void bumpAllocatorInit(void);