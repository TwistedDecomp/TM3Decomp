#include "vblank.h"

extern void puts(const char *s);
extern char D_80089200[];
extern void ChangeClearPAD(s32 a);
extern void ChangeClearRCnt(s32 a, s32 b);

void waitForTargetVBlank(s32 targetVBlank, s32 timeoutUnits) {
    volatile s32 timeout;
    s32 limit;

    timeout = timeoutUnits << 15;
    if (Vcount < targetVBlank) {
        limit = -1;
    loop:
        if (--timeout == limit) {
            puts(D_80089200);
            ChangeClearPAD(0);
            ChangeClearRCnt(3, 0);
            return;
        }
        if (Vcount < targetVBlank) {
            goto loop;
        }
    }
}
