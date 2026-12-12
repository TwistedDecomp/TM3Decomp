#include "part_matrix.h"

Matrix *sweetToothPartMatrix(RenderVehicle *owner, s32 slot, ModelPart *part) {
    PartMatrix *matrix = PART_RESULT_MATRIX;

    if (slot != owner->partAnimation.sweetTooth.selection + 4) {
        return 0;
    }
    {
        PartTranslation *translation = &matrix->translation;
        s32 x = part->position.x;
        s32 y = part->position.y;
        s32 z = part->position.z;

        translation->x = x;
        translation->y = y;
        translation->z = z;
    }
    setRotationMatrixY(owner->partAnimation.sweetTooth.rotationAngle, (Matrix *)matrix);
    composePartWithBase(matrix);
    return (Matrix *)matrix;
}
