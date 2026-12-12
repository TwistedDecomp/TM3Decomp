#include "part_matrix.h"

Matrix *outlawPartMatrix(RenderVehicle *owner, s32 slot, ModelPart *part) {
    if (slot != (u32)owner->partAnimation.outlaw.selection + 4) {
        return 0;
    }
    return (Matrix *)PART_BASE_MATRIX;
}
