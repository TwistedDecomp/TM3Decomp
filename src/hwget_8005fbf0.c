#include "common.h"

extern volatile u16 *D_80087968;

s32 GetIntrMask(void) {
    return *D_80087968;
}
