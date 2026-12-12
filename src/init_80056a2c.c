#include "pad_bios.h"

extern void ChangeClearPAD(s32);
extern void EnterCriticalSection(void);
extern void InitCARD2(s32);
extern void _copy_memcard_patch(void);
extern void _patch_card(void);
extern void _patch_card2(void);
extern void ExitCriticalSection(void);

void InitCARD(s32 a) {
    s32 x = a;

    ChangeClearPAD(0);
    EnterCriticalSection();
    if (ReadInitPadFlag() == 0) {
        x = 0;
    }
    InitCARD2(x);
    _copy_memcard_patch();
    _patch_card();
    _patch_card2();
    ExitCriticalSection();
}
