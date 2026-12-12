#include "part_matrix.h"

Matrix *firestarterPartMatrix(RenderVehicle *owner, s32 slot, ModelPart *part) {
    PartMatrix *matrix = PART_RESULT_MATRIX;

    copyPartPosition(&matrix->translation, part);
    setRotationMatrixY(owner->partAnimation.rotationAngle, (Matrix *)matrix);
    composePartWithBase(matrix);
    return (Matrix *)matrix;
}
