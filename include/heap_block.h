#ifndef TM3_HEAP_BLOCK_H
#define TM3_HEAP_BLOCK_H

#include "common.h"

typedef struct HeapBlock {
    struct HeapBlock *next;
    s32 units;
} HeapBlock;

#define firstFreeHeapBlock D_800896B8
#define gameHeapStart D_80089C60
extern HeapBlock *firstFreeHeapBlock;
extern u8 *gameHeapStart;
extern u8 *assetLoadBase;

void alignAddressToWord(u8 **address);
u8 *getAlignedAssetLoadBase(void);
u8 *getGameHeapStart(void);
void setGameHeapStart(u8 *address);
void resetGameHeap(void);
void initializeHeapFreeList(u8 *start, u32 bytes);
void *allocateHeapBlock(u32 bytes);
void freeHeapBlock(void *payload);
void linkOrMergeFreeBlock(HeapBlock *block, HeapBlock *successor);

#endif
