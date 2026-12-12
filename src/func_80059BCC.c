#include "gpu_queue_storage.h"

extern s32 *D_80080F64;
extern s32 *D_80080F74;
extern s32 *D_80080F58;
extern s32 D_80080F88;
extern volatile s32 D_80080F7C;
extern s32 D_80080F78;

extern s32 SetIntrMask(s32 a);
extern void gpuMemset(u8 *p, s32 b, s32 c);
extern s32 _version(s32 a);

s32 _reset(s32 mode) {
    s32 interruptState;

    interruptState = SetIntrMask(0);
    D_80080F7C = 0;
    D_80080F88 = interruptState;
    D_80080F78 = D_80080F7C;

    switch (mode & 7) {
    case 0:
    case 5:
        *D_80080F64 = 0x401;
        *D_80080F74 |= 0x800;
        *D_80080F58 = 0;
        gpuMemset(D_800D68D0, 0, sizeof(D_800D68D0));
        gpuMemset((u8 *)D_800D69D8, 0, sizeof(D_800D69D8));
        break;
    case 1:
    case 3:
        *D_80080F64 = 0x401;
        *D_80080F74 |= 0x800;
        *D_80080F58 = 0x2000000;
        *D_80080F58 = 0x1000000;
        break;
    }

    SetIntrMask(D_80080F88);
    if ((mode & 7) == 0) {
        return _version(mode);
    }
    return 0;
}
