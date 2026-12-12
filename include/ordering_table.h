#ifndef TM3_ORDERING_TABLE_H
#define TM3_ORDERING_TABLE_H

#include "common.h"

extern s32 orderingTableBucketCount;

u32 *ClearOTag(u32 *ot, s32 count);
u32 *ClearOTagR(u32 *ot, s32 count);

#endif
