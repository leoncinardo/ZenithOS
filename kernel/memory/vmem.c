
/* Implementation of Vmem

No quantum caches as I don't have an allocator to manage allocations smaller
than a standard page size(4KB). So for now an arena is a segment list

Boundary tags(BTs) follow a gerarchic structure as a BT that represents a span is put before
the ones of the segments inside the span:
 - [SPAN #0]
        - [segment]
        - [other segment]
        - ...
    - [SPAN #1]
        - [segment]
        - ...

*/

#include "memory/vmemInternal.h"
#include "utils.h"
#include <memory/vmem.h>
#include <memory/buddy.h>


static inline void arenaFreeListPush(boundaryTag_t *bt, arena_t *arena, const uint64_t i) {
    boundaryTag_t *dummy = arena->freeList[i];
}

static inline void arenaFreeListPop(boundaryTag_t *bt) {
    bt->segPrev->next = bt->next;
    bt->segNext->prev = bt->prev;
}


arena_t *vmemCreateArena(const char* name, void *base, size_t size, size_t quantum) {
    arena_t *newArena = vmemGetNewArena();
    if (UNLIKELY(!newArena)) return NULL;

    newArena->name = name;
    newArena->quantum = quantum;

    uintptr_t regionBase = (uintptr_t)ALIGN_DOWN(base, quantum);
    size_t regionSize = ALIGN_UP(size, quantum);

    while (regionSize) {
        /* i corresponds to:
            - freelist associated to the segment
            - the exponent of the segment size */
        uint64_t i = LOG2(regionSize);


    }

    return newArena;
}


void *vmemAlloc(arena_t *vmp, size_t size, int vmFlag) {

}


void vmemFree(arena_t *vmp, void *addr, size_t size) {

}


void *vmemAddToArena(arena_t *vmp, void *addr, size_t size, int vmFlag) {
    return NULL;
}