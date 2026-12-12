#include "common.h"

extern u8 D_800D82A4[];
extern void _padIntPad(void);
extern void pollPadVSyncCallback(void);

void _padSetVsyncParam(void) {
    u8 *base = D_800D82A4;
    *(void **)base = _padIntPad;
    *(void **)(base + 4) = pollPadVSyncCallback;
    *(s32 *)(base - 4) = 0;
    *(s32 *)(base + 8) = 0;
}
