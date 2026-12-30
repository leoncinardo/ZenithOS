
#pragma once

#include <memory/vmem.h>

arena_t *vmemGetNewArena(void);
boundaryTag_t *vmemGetNewBt(void);
void vmemFreeArena(arena_t *arena);
void vmemFreeBt(boundaryTag_t *bt);

