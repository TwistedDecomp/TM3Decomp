#include "normalize_registers.h"
#include "gte_macros.h"
extern const s16 vectorNormInvSqrtTable[];
s32 normalizeGteRegisterVector(void) {
    register u32 length __asm__("$2");
    register s32 leading __asm__("$3");
    register s32 scaleShift __asm__("$11");
    register s32 offset __asm__("$12");
    register s32 scale __asm__("$13");
    register s32 shift __asm__("$14");
    gte_ldir1(x);
    gte_ldir2(y);
    gte_ldir3(z);
    gte_sqr0();
    gte_stmac1(scaleShift);
    gte_stmac2(offset);
    gte_stmac3(scale);
    scaleShift = (u32)scaleShift + (u32)offset;
    length = (u32)scaleShift + (u32)scale;
    gte_ldlzcs(length);
    leading = 0;
    if ((s32)length >= 0) {
        gte_stlzcr(leading);
        __asm__ volatile("nop");
    }
    /* A negative squared length forces zero leading bits. Align the leading
     * bit pair to index the 192-entry reciprocal square-root table. */
    leading &= 0xfffe;
    __asm__("addi %0,%1,-24" : "=r"(scaleShift) : "r"(leading));
    __asm__ volatile(".set noreorder\n\tbgez %1,1f\n\tsllv %0,%2,%1\n\tneg %1,%1\n\tsrlv %0,%2,%1\n1:\n\t.set reorder"
                     : "=&r"(offset), "+r"(scaleShift) : "r"(length));
    __asm__("addi %0,%0,-64" : "+r"(offset));
    __asm__ volatile(".set noreorder\n\tbgez %0,1f\n\tsll %0,%0,1\n\tmove %0,$0\n1:\n\t.set reorder" : "+r"(offset));
    __asm__("lui %0,%%hi(vectorNormInvSqrtTable)\n\taddu %0,%0,%1\n\tlh %0,%%lo(vectorNormInvSqrtTable)(%0)" : "=&r"(scale) : "r"(offset) : "memory");
    gte_ldir1(x);
    gte_ldir2(y);
    gte_ldir3(z);
    gte_ldir0(scale);
    /* Compute the output exponent during the COP2 transfer latency. */
    shift = 31;
    __asm__ volatile("sub %0,%0,%1" : "+r"(shift) : "r"(leading));
    gte_gpf0();
    shift >>= 1;
    gte_stmac1(x);
    gte_stmac2(y);
    gte_stmac3(z);
    x >>= shift;
    y >>= shift;
    z >>= shift;
    return length;
}
