#include "heap_block.h"

u8 *gameHeapStart = 0;

u8 *getGameHeapStart(void) {
    return gameHeapStart;
}

void setGameHeapStart(u8 *address) {
    gameHeapStart = address;
    alignAddressToWord(&gameHeapStart);
}

void resetGameHeap(void) {
    alignAddressToWord(&gameHeapStart);
    initializeHeapFreeList(gameHeapStart, 0x801FF800u - (u32)gameHeapStart);
}
