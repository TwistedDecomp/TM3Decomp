#include "rounded_multiply.h"

s32 normalizeVec32To16(const s32 *vector, s16 *direction) {
    s32 length = vec32Length(vector);
    scaleVec32To16(direction, vector, length ? 0x40000000 / length : 0, 18);
    return length;
}
