#include "part_matrix.h"

Matrix *grimmPartMatrix(RenderVehicle *owner, s32 slot, ModelPart *part) {
    PartMatrix *matrix = PART_RESULT_MATRIX;

    copyPartPosition(&matrix->translation, part);
    setRotationMatrixY(owner->partAnimation.rotationAngle, (Matrix *)matrix);
    composePartWithBase(matrix);
    return (Matrix *)matrix;
}
