#include "normalize_registers.h"
s32 gteNormalizeVec16To16(const s16 *input, s16 *output) {
    x = input[0];
    y = input[1];
    z = input[2];
    /* Fall directly into normalizeAndStoreVec16, with x/y/z in registers. */
    __asm__ volatile(".if 0");
}
__asm__(".endif");
