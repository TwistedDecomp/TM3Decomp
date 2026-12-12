/* Both entry points consume the low signed half of each component.
 * ASPSX supplies the two COP2 hazard cycles before SQR. */
#include "gte_vector.h"
#include "gte_macros.h"

#if LENGTH_Q12
s32 gteVecLengthQ12(const s32 *vector) {
#else
s32 gteVecLength(const s32 *vector) {
#endif
    register u32 sum __asm__("$4");
    register u32 y __asm__("$9");
    register u32 z __asm__("$10");

    gte_ldlvl(vector);
#if LENGTH_Q12
    gte_sqr12();
#else
    gte_sqr0();
#endif
    gte_stmac1(sum);
    gte_stmac2(y);
    gte_stmac3(z);
    sum += y;
    /* Finish the sum in the SDK tail jump's delay slot. */
#if LENGTH_Q12
    __asm__ volatile(".set noreorder\n\tj SquareRoot12\n\taddu %0,%0,%1\n\t.set reorder\n\t.if 0"
                     : : "r"(sum), "r"(z));
#else
    __asm__ volatile(".set noreorder\n\tj SquareRoot0\n\taddu %0,%0,%1\n\t.set reorder\n\t.if 0"
                     : : "r"(sum), "r"(z));
#endif
}
__asm__(".endif");
