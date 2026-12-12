#include "common.h"

extern u16 *D_80087968;

s32 SetIntrMask(s32 mask) {
    u16 *maskRegister = D_80087968;
    u16 prev = *maskRegister;
    *maskRegister = mask;
    return prev;
}
