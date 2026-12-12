#ifndef TM3_FRAME_SYNC_H
#define TM3_FRAME_SYNC_H

#include "common.h"

enum { FRAME_DRAW, FRAME_SKIP_REQUESTED, FRAME_SKIP_ACTIVE };
extern volatile s32 verticalBlankCount, elapsedVerticalBlanks, drawSyncComplete;

void countFrameVBlank(void);
void markFrameDrawComplete(void);
void initializeFrameSyncCallbacks(void);
void clearFrameSyncCallbacks(void);
void installFrameSyncCallbacks(void);
void presentAndSyncFrame(void);
s32 isViewportInActivePair(s32 viewport);

#endif
