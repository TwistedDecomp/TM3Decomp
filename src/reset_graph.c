#include "interrupt_callbacks.h"
#include "gpu_driver.h"

extern s32 PsyqPrintf(const char *format, ...);
extern void gpuMemset(u8 *p, s32 v, s32 n);
extern void GPU_cw(s32 a);
extern s32 _reset(s32 a);

extern u8 D_80080E50[];
extern s32 D_80080E08[];
extern u16 D_80080ED0[];
extern u16 D_80080EDC[];
extern const char D_80088AD4[];
extern const char D_80088AF4[];

s32 ResetGraph(s32 cmd) {
    u8 *base;

    switch (cmd & 7) {
    case 0:
    case 3:
        PsyqPrintf(D_80088AD4, D_80080E08, D_80080E50);
        /* fallthrough */
    case 5:
        base = D_80080E50;
        gpuMemset(base, 0, 0x80);
        ResetCallback();
        GPU_cw((s32)D_80080E48 & 0xFFFFFF);
        *(volatile u8 *)base = _reset(cmd);
        base[1] = 1;
        ((u16 *)base)[2] = D_80080ED0[*(volatile u8 *)base * 2];
        ((u16 *)base)[3] = D_80080EDC[*(volatile u8 *)base * 2];
        gpuMemset(base + 0x10, -1, 0x5C);
        gpuMemset(base + 0x6C, -1, 0x14);
        return base[0];
    default:
        if (D_80080E50[2] >= 2) {
            D_80080E4C(D_80088AF4, cmd);
        }
        return D_80080E48->reset(1);
    }
}
