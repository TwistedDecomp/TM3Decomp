#include "gpu_driver.h"

extern u8 D_80080E52[];
extern const char D_80088B64[];

extern void gpuMemset(u8 *p, s32 v, s32 n);

void SetDispMask(s32 mask) {
    u8 *base = D_80080E52;

    if (*base >= 2) {
        D_80080E4C(D_80088B64, mask);
    }
    if (mask == 0) {
        gpuMemset(base + 0x6A, -1, 0x14);
    }
    D_80080E48->writeControl(mask ? 0x3000000 : 0x3000001);
}
