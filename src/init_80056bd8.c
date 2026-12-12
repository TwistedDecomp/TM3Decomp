#include "pad_bios.h"

extern void _remove_ChgclrPAD(void);
extern void EnterCriticalSection(void);
extern void _patch_pad(void);
extern void ExitCriticalSection(void);
extern void ChangeClearPAD(s32 a);
extern void InitPAD2(char *port1, s32 size1, char *port2, s32 size2);

s32 InitPAD(char *port1, s32 size1, char *port2, s32 size2) {
    _remove_ChgclrPAD();
    EnterCriticalSection();
    _patch_pad();
    ExitCriticalSection();
    ChangeClearPAD(0);
    SetPatchPad();
    InitPAD2(port1, size1, port2, size2);
    init_pad_flag = 1;
    return 1;
}
