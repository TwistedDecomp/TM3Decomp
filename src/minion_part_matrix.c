#include "part_matrix.h"

Matrix *minionPartMatrix(RenderVehicle *owner, s32 slot, ModelPart *part) {
    return (Matrix *)makeAdjustedPartMatrix(owner, slot, part);
}
