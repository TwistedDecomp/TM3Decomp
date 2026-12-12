#include "common.h"

extern u32 *D_80080F58[];
extern u32 *D_80080F54[];

u32 _param(u32 a) {
    *D_80080F58[0] = a | 0x10000000;
    return *D_80080F54[0] & 0xFFFFFF;
}
