#include "common.h"

extern s32 *D_80080F58[];
extern s32 *D_80080F54[];

s32 _version(s32 a0) {
    s32 *p;
    *D_80080F58[0] = 0x10000007;
    p = D_80080F54[0];
    if ((*p & 0xFFFFFF) == 2) goto chk;
    *p = (*D_80080F58[0] & 0x3FFF) | 0xE1001000;
    *(volatile s32 *)D_80080F54[0];
    return 0;
chk:
    if (!(a0 & 8)) return 1;
    *D_80080F58[0] = 0x09000001;
    return 2;
}