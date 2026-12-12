#include "common.h"

extern s32 *D_80080F58;
extern s32 *D_80080F5C;
extern s32 *D_80080F60;
extern s32 *D_80080F64;

void _cwc(s32 a) {
    *D_80080F58 = 0x04000002;
    *D_80080F5C = a;
    *D_80080F60 = 0;
    *D_80080F64 = 0x01000401;
}
