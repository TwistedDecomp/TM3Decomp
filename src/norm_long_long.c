#include "normalize_registers.h"
s32 gteNormalizeVec32To32(const s32 *input, s32 *output) {
    x = input[0];
    y = input[1];
    z = input[2];
    __asm__ volatile(".set noreorder\n\tmove $7,$31\n\tjal normalizeGteRegisterVector\n\tnop\n\t.set reorder"
                     : "+r"(x), "+r"(y), "+r"(z) : "r"(output)
                     : "$2", "$3", "$7", "$11", "$12", "$13", "$14", "hi", "lo", "memory");
    output[0] = x;
    output[1] = y;
    output[2] = z;
    __asm__ volatile(".set noreorder\n\tjr $7\n\tnop\n\t.set reorder\n\t.if 0");
}
__asm__(".endif");
