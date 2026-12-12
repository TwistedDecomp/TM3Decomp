#include "pad_bios.h"

extern s32 EnterCriticalSection(void);
extern s32 SysDeqIntRP(s32 a, void *b);
extern void ExitCriticalSection(void);

s32 RemovePatchPad(void) {
    EnterCriticalSection();
    SysDeqIntRP(1, &patch0);
    ExitCriticalSection();
    return 1;
}
