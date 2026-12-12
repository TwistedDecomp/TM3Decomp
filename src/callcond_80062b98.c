#include "libcomb.h"

extern s32 EnterCriticalSection(void);
extern void DelDrv(s32 *p);
extern void FlushCache(void);
extern void ExitCriticalSection(void);
extern s32 D_8008944C[];

void DelCOMB(void) {
    s32 a = EnterCriticalSection();
    DelDrv(D_8008944C);
    FlushCache();
    if (a == 1) ExitCriticalSection();
}
