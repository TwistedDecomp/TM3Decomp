#include "cd_read_state.h"

extern s32 CdReset(s32 mode);
extern int PsyqPrintf(const char *fmt, ...);
extern const char D_80088F20[]; /* "CdInit: Init failed\n" */

s32 CdInit(void) {
    s32 retries = 4;

loop:
    if (CdReset(1) != 1) {
        retries--;
        if (retries == -1) {
            PsyqPrintf(D_80088F20);
            return 0;
        }
        goto loop;
    }
    CdSyncCallback(deliverCdSyncEvent);
    CdReadyCallback(deliverCdReadyEvent);
    CdReadCallback(deliverCdReadEvent);
    CdReadMode(0);
    return 1;
}
