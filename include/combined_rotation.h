#ifndef TM3_COMBINED_ROTATION_H
#define TM3_COMBINED_ROTATION_H
#include "effect_matrix.h"
#include "gte_trig_tables.h"
#include "gte_macros.h"

/* rcossin_tbl contains packed signed Q12 sine/cosine samples. Preserve the
 * signed-add overflow at INT_MIN before reducing the angle to 12 bits. */
#define TRIG_PAIR(pair, sign) do { \
    sign = (s32)pair >> 31; \
    __asm__ volatile("add %0,%0,%1" : "+r"(pair) : "r"(sign)); \
    pair = ((pair ^ sign) & 4095u) << 2; \
    __asm__ volatile("add %0,%0,%1" : "+r"(pair) : "r"(table)); \
    pair = ((const TrigSample *)pair)->packed; \
} while (0)
#define RESTORE_SINE(sine, sign) do { \
    __asm__ volatile("add %0,%0,%1" : "+r"(sine) : "r"(sign)); \
    sine ^= sign; \
} while (0)
#endif
