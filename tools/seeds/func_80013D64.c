#include "gte_square.h"
#include "gte_sqrt.h"

s32 func_80013D64(GteVector *vector) {
    GteVector squared;
    u32 sum;

    Square0(vector, &squared);
    sum = (u32)squared.component[0] + squared.component[1] + squared.component[2];
    return SquareRoot0((s32)sum);
}
