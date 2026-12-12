#include "part_matrix.h"

Matrix *augerPartMatrix(RenderVehicle *owner, s32 slot, ModelPart *part) {
    PartMatrix *matrix = PART_RESULT_MATRIX;

    copyPartPosition(&matrix->translation, part);
    setRotationMatrixZ(owner->partAnimation.rotationAngle, (Matrix *)matrix);
    composePartWithBase(matrix);
    return (Matrix *)matrix;
}
