#ifndef TM3_AXIS_ROTATION_SAMPLE_H
#define TM3_AXIS_ROTATION_SAMPLE_H

#include "effect_matrix.h"
#include "gte_trig_tables.h"

/* The R3000A traps on signed addition (including the absolute value of INT_MIN).
 * The table load uses its delay slot to preserve the matrix pointer. */
#define LOAD_AXIS_ROTATION(angle, matrix, out, cosine, sine, one) do { \
    register u32 sign __asm__("$6"); \
    register const TrigSample *table __asm__("$3") = rcossin_tbl; \
    register u32 pair __asm__("$4") = (u32)angle; \
    sign = (s32)pair >> 31; \
    __asm__ volatile("add %0,%0,%1" : "=r"(pair) : "r"(sign), "0"(pair)); \
    pair = (pair ^ sign) & 4095; \
    pair <<= 2; \
    __asm__ volatile("add %0,%0,%1" : "=r"(pair) : "r"(table), "0"(pair)); \
    __asm__ volatile("lw %0,0(%0)\n\tmove %1,%2" \
                     : "=&r"(pair), "=r"(out) : "r"(matrix), "0"(pair) : "memory"); \
    one = 4096; \
    sine = pair << 16; \
    cosine = pair >> 16; \
    sine >>= 16; \
    __asm__ volatile("add %0,%0,%1" : "=r"(sine) : "r"(sign), "0"(sine)); \
    sine ^= sign; \
} while (0)

#endif
