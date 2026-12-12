#ifndef TM3_DRAW_SYNC_H
#define TM3_DRAW_SYNC_H

#include "common.h"

typedef void (*DrawCallback)(void);
s32 DrawSync(s32 mode);
u32 DrawSyncCallback(DrawCallback callback);

#endif
