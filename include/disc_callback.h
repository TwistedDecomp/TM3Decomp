#ifndef TM3_DISC_CALLBACK_H
#define TM3_DISC_CALLBACK_H

#include "common.h"

typedef void (*DiscCallback)(u8 status, u8 *result);

s32 CdInit(void);
void deliverCdSyncEvent(u8 status, u8 *result);
void deliverCdReadyEvent(u8 status, u8 *result);
void deliverCdReadEvent(u8 status, u8 *result);

s32 CdSync(s32 mode, u8 *result);
s32 CdReady(s32 mode, u8 *result);
DiscCallback CdSyncCallback(DiscCallback callback);
DiscCallback CdReadyCallback(DiscCallback callback);

#endif
