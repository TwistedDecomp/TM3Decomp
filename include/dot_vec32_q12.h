/* Shared function body for dotVec32By16 and dotVec32By32. Each translation
 * unit supplies its public name and the signed type of the right-hand vector. */
#include "rounded_multiply.h"

#define START_DOT_PRODUCT(left, right) \
    __asm__ volatile("mult %0,%1" : : "r"(left), "r"(right) : "hi", "lo")
#define READ_DOT_PRODUCT(low, high) \
    __asm__ volatile("mflo %0\n\tmfhi %1" : "=r"(low), "=r"(high))

s32 DOT_FUNCTION(const s32 *left, const DOT_RIGHT *right) {
    register s32 xzLeft __asm__("$10");
    register s32 xzRight __asm__("$11");
    register s32 yLeft __asm__("$12");
    register s32 yRight __asm__("$13");
    register u32 highShift __asm__("$9");
    u32 lowShift;
    u32 low;
    register u32 high __asm__("$2");
    register u32 productLow __asm__("$14");
    register u32 productHigh __asm__("$15");
    register u32 carry __asm__("$8");

    xzLeft = left[0];
    xzRight = right[0];
    highShift = 32;
    START_DOT_PRODUCT(xzLeft, xzRight);
    __asm__("li %0,12" : "=r"(lowShift));
    yLeft = left[1];
    yRight = right[1];
    READ_DOT_PRODUCT(low, high);
    highShift -= lowShift;
    lowShift -= 1;

    START_DOT_PRODUCT(yLeft, yRight);
    xzLeft = left[2];
    xzRight = right[2];
    READ_DOT_PRODUCT(productLow, productHigh);
    low += productLow;
    carry = low < productLow;
    START_DOT_PRODUCT(xzLeft, xzRight);
    high += carry;
    high += productHigh;

    READ_DOT_PRODUCT(productLow, productHigh);
    low += productLow;
    carry = low < productLow;
    high += carry;
    high += productHigh;

    low >>= lowShift;
    carry = low & 1;
    low >>= 1;
    high <<= highShift;
    high = low | high;

    /* The signed rounding add runs in the delay slot of the compiler's
     * return jump. Keep the result in v0 and the rounding bit in t0. */
    __asm__ volatile(".set noreorder" : "=r"(high) : "0"(high), "r"(carry));
    return high;
}

/* At -G 0 stock cc1psx emits this file-scope instruction immediately after
 * the return jump. A signed overflow must trap here, at entry + 0x84. */
__asm__("add $2,$2,$8\n\t.set reorder");
