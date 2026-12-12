#include "common.h"

extern u8 D_800D82A0[];
extern s32 EnterCriticalSection(void);
extern void ChangeClearRCnt(s32 a, s32 b);
extern s32 SysDeqIntRP(s32 a, u8 *p);
extern void ExitCriticalSection(void);

void _padStopCom(void) {
    EnterCriticalSection();
    ChangeClearRCnt(3, 1);
    SysDeqIntRP(2, D_800D82A0);
    ExitCriticalSection();
}
