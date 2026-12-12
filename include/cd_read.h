#ifndef TM3_CD_READ_H
#define TM3_CD_READ_H

#include "disc_callback.h"

enum {
    CdlModeSize0 = 0x10,
    CdlModeSize1 = 0x20,
    CdlModeRT = 0x40,
    CdlModeSpeed = 0x80,
    CdlModeStream = 0x100
};

void CdReadBreak(void);
s32 CdRead(s32 sectors, u32 *buffer, s32 mode);
s32 CdRead2(s32 mode);
s32 CdReadSync(s32 mode, u8 *result);
DiscCallback CdReadCallback(DiscCallback callback);
s32 CdReadMode(s32 mode);

#endif
