
/* Stuff to allocate/free physical memory for Vmem to use internally 

*/

#include <memory/vmemInternal.h>
#include <memory/buddy.h>

#include <utils.h>


typedef struct listNode {
    struct listNode *next;

} listNode_t;


static listNode_t *arenaFreeList = NULL;
static listNode_t *btFreeList = NULL;



// -- Free list manipulation --



static bool populateArenaFreeList(void) {
    uintptr_t newPage = HHDM_TO_VIRT(buddyAllocPage(0));
    if (UNLIKELY(!newPage)) return false;

    for (size_t i = 0; (i + sizeof(struct vmemArena)) <= SIZE_4KB; i += sizeof(struct vmemArena)) {
        listNode_t *newNode = (listNode_t *)(newPage + i);

        newNode->next = arenaFreeList;
        arenaFreeList = newNode;
    }

    return true;
}

static bool populateBtFreeList(void) {
    uintptr_t newPage = HHDM_TO_VIRT(buddyAllocPage(0));
    if (UNLIKELY(!newPage)) return false;

    for (size_t i = 0; (i + sizeof(struct boundaryTag)) <= SIZE_4KB; i += sizeof(struct boundaryTag)) {
        listNode_t *newNode = (listNode_t *)(newPage + i);

        newNode->next = btFreeList;
        btFreeList = newNode;
    }

    return true;
}


static inline void *getNodeFromFreeList(listNode_t **head) {
    listNode_t *newNode = *head;
    *head = newNode->next;

    return newNode;
}

static inline void pushNodeToFreeList(listNode_t **head, void *addr) {
    listNode_t *newNode = addr;

    newNode->next = *head;
    *head = newNode;
}



// -- Actual functions we care about --



arena_t *vmemGetNewArena(void) {
    if (!arenaFreeList) if (UNLIKELY(!populateArenaFreeList())) return NULL;

    return getNodeFromFreeList(&arenaFreeList);
}

boundaryTag_t *vmemGetNewBt(void) {
    if (!btFreeList) if (UNLIKELY(!populateBtFreeList())) return NULL;

    return getNodeFromFreeList(&btFreeList);
}

void vmemFreeArena(arena_t *arena) {
    pushNodeToFreeList(&arenaFreeList, arena);
}

void vmemFreeBt(boundaryTag_t *bt) {
    pushNodeToFreeList(&btFreeList, bt);
}
