#include "part_matrix.h"

Matrix *darksidePartMatrix(RenderVehicle *owner, s32 slot, ModelPart *part) {
    return (Matrix *)makeAdjustedPartMatrix(owner, slot, part);
}
