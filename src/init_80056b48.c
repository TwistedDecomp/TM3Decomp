#include "pad_bios.h"

extern void _remove_ChgclrPAD(void);
extern void EnterCriticalSection(void);
extern void _patch_pad(void);
extern void ExitCriticalSection(void);
extern void ChangeClearPAD(s32 a);
extern void PAD_init2(s32 mode, s32 *table, s32 arg2, s32 arg3);

s32 PAD_init(s32 mode, s32 *table, s32 arg2, s32 arg3) {
    _remove_ChgclrPAD();
    EnterCriticalSection();
    _patch_pad();
    ExitCriticalSection();
    ChangeClearPAD(0);
    SetPatchPad();
    PAD_init2(mode, table, arg2, arg3);
    init_pad_flag = 1;
    return 1;
}
