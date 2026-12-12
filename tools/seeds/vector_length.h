#ifndef TM3_VECTOR_LENGTH_H
#define TM3_VECTOR_LENGTH_H

#include "common.h"

static inline u64 vectorProduct(s32 a, s32 b) {
    return (u64)((s64)a * b);
}

static inline u64 vectorSquaredLength(const s32 *v) {
    return vectorProduct(v[0], v[0]) + vectorProduct(v[1], v[1]) + vectorProduct(v[2], v[2]);
}

static inline s32 roundedQ12(u64 value) {
    return (u32)(value >> 12) + ((u32)(value >> 11) & 1);
}

/* LZCR counts leading copies of the sign bit, including the sign bit. */
static inline u32 leadingSignPairs(u32 value) {
    u32 bits = 0;
    if ((s32)value < 0)
        value = ~value;
    while (bits < 32 && !(value & 0x80000000U)) {
        value <<= 1;
        bits++;
    }
    return bits / 2;
}

/* Consume one pair of input bits per root bit. The comparison is signed. */
static inline void takeRootDigit(u32 *root, u32 *remainder, u32 pair) {
    u32 trial;
    *remainder |= pair;
    *root <<= 1;
    trial = (*root << 1) + 1;
    if ((s32)*remainder >= (s32)trial) {
        *remainder -= trial;
        (*root)++;
    }
    *remainder <<= 2;
}

s32 func_80013BA0(u32 value, s32 unusedFractionalBits);
s32 func_80013C00(u32 high, u32 low, u32 fractionalBits);

#endif
