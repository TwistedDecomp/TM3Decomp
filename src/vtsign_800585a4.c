#include "common.h"

typedef s32 (*FN4)(s32, s32, s32, s32);

typedef struct {
    u8 pad[0x38];
    FN4 fn;
} VT;

extern VT *D_80080E48;

s32 GetODE(s32 a, s32 b, s32 c, s32 d) {
    return (s32)((u32)D_80080E48->fn(a, b, c, d) >> 31);
}
