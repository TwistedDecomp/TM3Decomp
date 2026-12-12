#include "rounded_multiply.h"

void getVec32DirectionAndLength(const s32 *vector, s16 *direction, s32 *length) {
    *length = normalizeVec32To16(vector, direction);
}
