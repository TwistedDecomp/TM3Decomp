#include "normalize_registers.h"
s32 gteNormalizeVec32To16(const s32 *input, s16 *output) {
    x = input[0];
    y = input[1];
    z = input[2];
    __asm__ volatile(".set noreorder\n\tj normalizeAndStoreVec16\n\tnop\n\t.set reorder\n\t.if 0" : : "r"(x), "r"(y), "r"(z), "r"(output));
}
__asm__(".endif");
