#include "normalize_registers.h"
register s16 *output __asm__("$5");
s32 normalizeAndStoreVec16(void) {
    __asm__ volatile(".set noreorder\n\tmove $7,$31\n\tjal normalizeGteRegisterVector\n\tnop\n\t.set reorder"
                     : "+r"(x), "+r"(y), "+r"(z) : "r"(output)
                     : "$2", "$3", "$7", "$11", "$12", "$13", "$14", "hi", "lo", "memory");
    output[0] = x;
    output[1] = y;
    output[2] = z;
    __asm__ volatile(".set noreorder\n\tjr $7\n\tnop\n\t.set reorder\n\t.if 0");
}
__asm__(".endif");
