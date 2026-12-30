
#pragma once

#include <stdint.h>
#include <stddef.h>


#define MAX_FREELISTS 10
#define MAX_HASH_TABLES 10

enum vmFlags : int {
    VM_BESTFIT,
    VM_INSTANTFIT,
    VM_NEXTFIT
};

typedef enum {
    VMEM_SEG_ALLOCATED,
    VMEM_SEG_FREE

} segType_t;


/* Every boundary tag is in one of these 2:
    - doubly linked list of free segments of whose size is in [2^n, 2^(n+1)[ 
    - hash table of allocated segments
So every segment is either free or allocated */
typedef struct boundaryTag {
    uintptr_t segBase;
    size_t segSize;
    segType_t segType;

    struct boundaryTag *segPrev;
    struct boundaryTag *segNext;

    struct boundaryTag *prev;
    struct boundaryTag *next;

} boundaryTag_t;


typedef struct vmemArena {
    const char *name;
    size_t quantum;

    boundaryTag_t segList; // This is a dummy node

    boundaryTag_t *freeList[MAX_FREELISTS];
    boundaryTag_t *hashTable[MAX_HASH_TABLES];

    /* Bit i is associated to freeList[i], which is set if the
       the free list is not empty */
    uint64_t freeListBitmap;

} arena_t;
