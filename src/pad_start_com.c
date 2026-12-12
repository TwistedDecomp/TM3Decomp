#include "pad_alignment.h"
#include "serial_port.h"

extern s32 _padIntExec;
extern u8 D_800D82A0[];
extern volatile InterruptRegisters *D_80087C34;
extern PadPort *_padInfoDir;
extern void (*_padFuncClrInfo)(PadPort *port);
extern s32 D_800D82B0[];

extern s32 EnterCriticalSection(void);
extern s32 SysDeqIntRP(s32 port, u8 *buffer);
extern s32 SysEnqIntRP(s32 port, u8 *buffer);
extern void ChangeClearRCnt(s32 event, s32 mode);
extern void ExitCriticalSection(void);

void _padStartCom(void) {
    volatile InterruptRegisters *control;

    _padIntExec = 0;
    EnterCriticalSection();
    SysDeqIntRP(2, D_800D82A0);
    SysEnqIntRP(2, D_800D82A0);

    control = D_80087C34;
    control->status = ~1u;
    control->mask |= 1;
    ChangeClearRCnt(3, 0);

    ExitCriticalSection();
    _padFuncClrInfo(&_padInfoDir[0]);
    _padFuncClrInfo(&_padInfoDir[1]);

    D_800D82B0[0] = D_800D82B0[1] = 0;
    _padIntExec = 1;
}
