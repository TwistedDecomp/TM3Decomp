#include "octagonal_distance.h"

s32 approximateDistance3D(s32 x, s32 y, s32 z) {
    s32 sign;
    s32 swap;
    s32 absX;

    sign = x >> 31;
    x ^= sign;
    x -= sign;
    sign = y >> 31;
    y ^= sign;
    y -= sign;
    sign = z >> 31;
    z ^= sign;
    absX = x;
    z -= sign;

    /* Sort the magnitudes in ascending order. */
    if (z < absX) {
        swap = absX;
        x = z;
        z = swap;
    }
    if (y < x) {
        swap = x;
        x = y;
        y = swap;
    }
    if (z < y) {
        swap = y;
        y = z;
        z = swap;
    }

    /* Approximate length with weights 1, 1/2 and 1/4, largest first. */
    z += y / 2;
    return z + x / 4;
}
