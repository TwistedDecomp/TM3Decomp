#include "heap_block.h"

HeapBlock *firstFreeHeapBlock = 0;

void initializeHeapFreeList(u8 *start, u32 bytes) {
    HeapBlock *first;
    if (!start || !(bytes >> 3))
        return;
    /* The unit count comes from the original byte count, before aligning start. */
    while ((u32)start & 7)
        ++start;
    first = (HeapBlock *)start;
    first->next = 0;
    first->units = bytes >> 3;
    firstFreeHeapBlock = first;
}

void *allocateHeapBlock(u32 bytes) {
    HeapBlock **link;
    HeapBlock *block;
    HeapBlock *remainder;
    s32 units;
    s32 blockSize;

    u32 requested = bytes;
    if (!requested)
        return 0;
    /* Include the eight-byte header and round up to an eight-byte unit. */
    blockSize = requested + 15;
    units = (u32)blockSize >> 3;
    link = &firstFreeHeapBlock;
    if (*link) {
        do {
            HeapBlock *cursor = *link;
            if (cursor->units >= units)
                break;
            link = &cursor->next;
        } while (*link);
    }
    block = *link;
    if (block) {
        blockSize = block->units;
        if (units == blockSize) {
            *link = block->next;
        } else {
            blockSize -= units;
            block->units = units;
            remainder = *link + units;
            remainder->units = blockSize;
            remainder->next = (*link)->next;
            *link = remainder;
        }
        block++;
    }
    return block;
}
