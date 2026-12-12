#include "heap_block.h"

/* The initialized definition is in heap_allocation.c. This TU needs the
 * tentative declaration for PsyQ to select GP-relative free-list accesses. */
HeapBlock *firstFreeHeapBlock;

/*
 * Return a block to the free list, which is kept in address order. The block
 * header sits just before the payload. An empty list or a block below the
 * head makes the block the new head; otherwise the list is walked to the
 * block's predecessor and the block is linked in after it.
 */
void freeHeapBlock(void *payload) {
    HeapBlock *head = firstFreeHeapBlock;
    HeapBlock *cursor;
    HeapBlock *block;

    payload = (HeapBlock *)payload - 1;
    cursor = payload;
    block = cursor;

    if (!head) {
        firstFreeHeapBlock = cursor;
        cursor->next = 0;
    } else if ((u32)cursor < (u32)head) {
        linkOrMergeFreeBlock(cursor, head);
        firstFreeHeapBlock = cursor;
    } else {
        HeapBlock *predecessor;

        cursor = head;
        while (cursor->next) {
            if ((u32)cursor < (u32)block && (u32)block < (u32)cursor->next)
                break;
            cursor = cursor->next;
        }

        if (!cursor->next)
            block->next = 0;
        else
            linkOrMergeFreeBlock(block, cursor->next);
        predecessor = cursor;
        cursor = block;
        linkOrMergeFreeBlock(predecessor, cursor);
    }
}
