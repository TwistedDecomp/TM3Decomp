#include "vector_normalize.h"

s32 func_8001E470(const TransformAxis *input, TransformAxis *output) {
    TransformVector unit;
    u32 squaredLength = normalizeComponents(input->x, input->y, input->z, &unit);

    output->x = unit.x;
    output->y = unit.y;
    output->z = unit.z;
    return squaredLength;
}
