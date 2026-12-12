#include "vector_normalize.h"

s32 func_8001E430(const GteVector *input, TransformAxis *output) {
    TransformVector unit;
    u32 squaredLength = normalizeComponents(input->component[0], input->component[1], input->component[2], &unit);

    output->x = unit.x;
    output->y = unit.y;
    output->z = unit.z;
    return squaredLength;
}
