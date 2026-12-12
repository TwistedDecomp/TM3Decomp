#include "common.h"

extern u8 *D_80087C34;
extern void (*D_80087BFC)(void);

s32 pollPadVSyncCallback(void) {
    u8 *p = D_80087C34;
    if (!(*(s32 *)(p + 4) & 1)) return 0;
    if (!(*(s32 *)p & 1)) return 0;
    if (D_80087BFC) D_80087BFC();
    return 1;
}
