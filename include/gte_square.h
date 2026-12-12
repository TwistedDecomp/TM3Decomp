#ifndef TM3_GTE_SQUARE_H
#define TM3_GTE_SQUARE_H

#include "common.h"

typedef struct {
    s32 component[3], pad;
} GteVector;

GteVector *Square0(GteVector *input, GteVector *output);
GteVector *Square12(GteVector *input, GteVector *output);

#endif
