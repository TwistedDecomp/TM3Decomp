#include "heap_block.h"

void linkOrMergeFreeBlock(HeapBlock *block, HeapBlock *successor) {
    if (block + block->units == successor) {
        block->units += successor->units;
        block->next = successor->next;
    } else {
        block->next = successor;
    }
}
