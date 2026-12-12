/* Consume two radicand bits per root digit. The GTE counts leading sign
 * bits, and the R3000A variable shifts take their count modulo 32. */
#include "rounded_multiply.h"

#if WIDE_RADICAND
s32 sqrt64Fixed(u32 word, u32 lowerWord, u32 fraction) {
    register u32 value __asm__("$4");
    register u32 digits __asm__("$6");
#else
s32 sqrtQ12(u32 word, s32 unusedFraction) {
    register u32 value __asm__("$4");
    register u32 digits __asm__("$5");
#endif
    register u32 root __asm__("$2");
    register u32 remainder __asm__("$8");
    register u32 trial __asm__("$9");
    register u32 bits __asm__("$10");
    register u32 shift __asm__("$11");
#if WIDE_RADICAND
    register u32 low __asm__("$5");
    low = lowerWord;
#endif
    value = word;
    __asm__ volatile("mtc2 %0,$30" : : "r"(value));
    __asm__ volatile("addiu %0,$0,0\n\taddiu %1,$0,0" : "=r"(root), "=r"(remainder));
    __asm__ volatile("mfc2 %0,$31" : "=r"(shift));
#if WIDE_RADICAND
    digits = (fraction >> 1) + 32;
#else
    digits = 22;
#endif
    shift = (s32)shift >> 1;
    __asm__("sub %0,%0,%1" : "+r"(digits) : "r"(shift));
    shift <<= 1;
    __asm__("sllv %0,%0,%1" : "+r"(value) : "r"(shift));
#if WIDE_RADICAND
    bits = 32;
    __asm__("sub %0,%0,%1" : "+r"(bits) : "r"(shift));
    __asm__("srlv %0,%1,%0" : "+r"(bits) : "r"(low));
    value |= bits;
    __asm__("sllv %0,%0,%1" : "+r"(low) : "r"(shift));
#endif
    do {
        bits = value >> 30;
        remainder |= bits;
        value <<= 2;
#if WIDE_RADICAND
        bits = low >> 30;
        value |= bits;
        low <<= 2;
#endif
        root <<= 1;
        trial = root << 1;
        trial++;
        bits = (s32)remainder < (s32)trial;
        digits--;
        if (!bits) {
            remainder -= trial;
            root++;
        }
        remainder <<= 2;
    } while (digits);
    return root;
}
