#include "vector_normalize.h"

s32 func_8001E444(const GteVector *input, GteVector *output) {
    TransformVector unit;
    u32 squaredLength = normalizeComponents(input->component[0], input->component[1], input->component[2], &unit);

    output->component[0] = unit.x;
    output->component[1] = unit.y;
    output->component[2] = unit.z;
    return squaredLength;
}
