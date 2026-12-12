#include "common.h"

extern u8 D_80080E60[];
extern void PsyqMemcpy(u8 *dst, u8 *src, s32 len);

u8 *GetDrawEnv(u8 *p) {
    PsyqMemcpy(p, D_80080E60, 0x5C);
    return p;
}
