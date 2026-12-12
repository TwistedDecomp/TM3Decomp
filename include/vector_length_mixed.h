/* The translation unit chooses the square-root ABI. Both versions accumulate
 * three signed squares into the unsigned high and low words. */
#include "rounded_multiply.h"

#define START_SQUARE(value) \
    __asm__ volatile("mult %0,%0" : : "r"(value) : "lo", "hi")
#define READ_SQUARE(low, high) \
    __asm__ volatile("mflo %0\n\tmfhi %1" : "=r"(low), "=r"(high))

/* With the conditional disabled, cc1psx emits a second, unreachable return
 * after the tail jump. Keep both forms available for full-object comparison. */
#if OMIT_UNREACHABLE_RETURN
#define END_TAIL "\n\t.if 0"
#else
#define END_TAIL ""
#endif

#if LENGTH_Q12
s32 vec32LengthQ12(const s32 *vector) {
    register const s32 *components __asm__("$6");
#else
s32 vec32Length(const s32 *vector) {
    register const s32 *components __asm__("$7");
#endif
    register s32 xz __asm__("$9");
    register s32 y __asm__("$10");
#if LENGTH_Q12
    register u32 low __asm__("$4");
    register u32 high __asm__("$13");
#else
    register u32 low __asm__("$5");
    register u32 high __asm__("$4");
#endif
    register u32 squareLow __asm__("$11");
    register u32 squareHigh __asm__("$12");
    register u32 carry __asm__("$8");
#if LENGTH_Q12
    register u32 fractionBits __asm__("$5");
    register u32 highShift __asm__("$14");
    register u32 lowShift __asm__("$15");
#else
    register u32 fractionBits __asm__("$6");
#endif

    xz = vector[0];
    components = vector;
    START_SQUARE(xz);
#if LENGTH_Q12
    y = components[1];
    highShift = 32;
    __asm__("li %0,12" : "=r"(fractionBits));
    READ_SQUARE(low, high);
    highShift -= fractionBits;
    lowShift = fractionBits - 1;
#else
    READ_SQUARE(low, high);
    y = components[1];
    __asm__("xor %0,%0,%0" : "=r"(fractionBits));
#endif

    START_SQUARE(y);
    xz = components[2];
#if LENGTH_Q12
    __asm__ volatile("nop");
#endif
    READ_SQUARE(squareLow, squareHigh);
    low += squareLow;
    carry = low < squareLow;
    START_SQUARE(xz);
    high += carry;
    high += squareHigh;

    READ_SQUARE(squareLow, squareHigh);
    low += squareLow;
    carry = low < squareLow;
    high += carry;
#if LENGTH_Q12
    high += squareHigh;
    low >>= lowShift;
    carry = low & 1;
    low >>= 1;
    high <<= highShift;
    low |= high;

    /* sqrtQ12(rounded, 12). Signed overflow traps in the jump delay slot. */
    __asm__ volatile(".set noreorder\n\tj sqrtQ12\n\tadd %0,%0,%1\n\t.set reorder" END_TAIL
                     : : "r"(low), "r"(carry), "r"(fractionBits));
#else
    /* sqrt64Fixed(high, low, 0). Its high word is completed in the delay slot. */
    __asm__ volatile(".set noreorder\n\tj sqrt64Fixed\n\taddu %0,%0,%1\n\t.set reorder" END_TAIL
                     : : "r"(high), "r"(squareHigh), "r"(low), "r"(fractionBits));
#endif
}

#if OMIT_UNREACHABLE_RETURN
__asm__(".endif");
#endif
