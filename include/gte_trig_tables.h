#ifndef TM3_GTE_TRIG_TABLES_H
#define TM3_GTE_TRIG_TABLES_H

#include "common.h"

typedef union {
    struct {
        s16 sine, cosine;
    } part;
    s32 packed;
} TrigSample;

/* PsyQ LIBGTE. One turn has 4096 steps, and each component is signed Q12. */
extern const TrigSample rcossin_tbl[4096];
extern const s16 rsin_tbl[1025]; /* quarter turn, including both endpoints */

#endif
