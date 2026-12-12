#ifndef TM3_ROUNDED_VECTOR_PRODUCT_H
#define TM3_ROUNDED_VECTOR_PRODUCT_H

#include "rounded_multiply.h"

static inline void startVectorProduct(s32 component, s32 scale) {
    __asm__ volatile("mult %0,%1" : : "r"(component), "r"(scale) : "hi", "lo");
}

/* Read LO first and expose the discarded rounding bit. Variable shifts on
 * R3000A use the low five bits of the count, even for 0 or 32 bit scaling. */
#define READ_VECTOR_PRODUCT(low, high, lowShift, roundBit) do { \
    __asm__ volatile("mflo %0\n\tmfhi %1" : "=r"(low), "=r"(high)); \
    __asm__("srlv %0,%0,%1" : "=r"(low) : "r"(lowShift), "0"(low)); \
    (roundBit) = (low) & 1; \
} while (0)

#define ROUND_VECTOR_WORDS(result, low, high, highShift, roundBit) do { \
    (low) >>= 1; \
    __asm__("sllv %0,%0,%1" : "=r"(high) : "r"(highShift), "0"(high)); \
    (result) = (low) | (high); \
    (result) += (roundBit); \
} while (0)

static inline void storeVectorComponent(void *out, u32 componentSize, int index, u32 value) {
    if (componentSize == sizeof(s16))
        ((s16 *)out)[index] = value;
    else
        ((s32 *)out)[index] = value;
}

/* The caller has started X and snapshotted the other inputs. Start Y and Z
 * after reading the previous product, while its rounding and store finish. */
static inline void storeRoundedVector(void *out, u32 componentSize, s32 y, s32 z, s32 scale,
                                      u32 lowShift, u32 highShift, u32 baseX, u32 baseY, u32 baseZ) {
    u32 low, high, roundBit, result;

    READ_VECTOR_PRODUCT(low, high, lowShift, roundBit);
    startVectorProduct(y, scale);
    ROUND_VECTOR_WORDS(result, low, high, highShift, roundBit);
    result += baseX;
    storeVectorComponent(out, componentSize, 0, result);

    READ_VECTOR_PRODUCT(low, high, lowShift, roundBit);
    startVectorProduct(z, scale);
    ROUND_VECTOR_WORDS(result, low, high, highShift, roundBit);
    result += baseY;
    storeVectorComponent(out, componentSize, 1, result);

    READ_VECTOR_PRODUCT(low, high, lowShift, roundBit);
    ROUND_VECTOR_WORDS(result, low, high, highShift, roundBit);
    result += baseZ;
    storeVectorComponent(out, componentSize, 2, result);
}

#endif
