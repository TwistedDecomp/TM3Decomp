#include "libcomb.h"

extern s32 EnterCriticalSection(void);
extern void AddDrv(s32 *p);
extern void ExitCriticalSection(void);
extern s32 D_80087B7C[];

void AddCOMB(void) {
    s32 a = EnterCriticalSection();
    AddDrv(D_80087B7C);
    if (a == 1) ExitCriticalSection();
}
