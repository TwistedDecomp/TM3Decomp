#include "gpu_image.h"

typedef struct {
    u8 pad8[0x8];
    s32 fn8;          /* 0x8 */
    u8 padC[0xC];
    s32 unk18;        /* 0x18 */
} VT;

extern VT *D_80080E48;
extern const char D_80088BE0[];

typedef s32 (*FN4)(s32, void *, s32, s32);

s32 MoveImage(GpuRect *m, s32 a, s32 b) {
    VT *vt;
    FN4 fn;
    s32 packed;
    s32 zero;

    logGpuImageRect(D_80088BE0, m);

    if (m->width == 0) {
        return -1;
    }
    if (m->height != 0) {
        u32 *base = &gpuMovePacket.words[2];
        s32 w0 = *(s32 *)m;
        zero = 0;
        vt = D_80080E48;
        packed = ((u32)b << 16) | (a & 0xFFFF);

        base[1] = packed;
        base[zero] = w0;
        base[2] = *(s32 *)((u8 *)m + 4);

        fn = (FN4)vt->fn8;
        return fn(vt->unk18, &base[-2], 0x14, 0);
    }
    return -1;
}
