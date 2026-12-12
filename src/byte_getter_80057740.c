#include "common.h"

extern u8 D_80080E52[];

s32 GetGraphDebug(void) {
    return D_80080E52[0];
}
