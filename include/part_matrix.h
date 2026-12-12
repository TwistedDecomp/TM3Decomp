#ifndef PART_MATRIX_H
#define PART_MATRIX_H

#include "common.h"
#include "effect_matrix.h"
#include "psyq_matrix.h"
#include "vehicle_render.h"

typedef struct {
    s32 x, y, z;
} PartTranslation;

typedef struct {
    s16 rotation[3][3];
    s16 pad;
    PartTranslation translation;
} PartMatrix;

#define PART_BASE_MATRIX ((PartMatrix *)0x1f800080)
#define PART_RESULT_MATRIX ((PartMatrix *)0x1f8000a0)

static inline void composePartWithBase(PartMatrix *matrix) {
    CompMatrix((Matrix *)PART_BASE_MATRIX, (Matrix *)matrix, (Matrix *)matrix);
}

static inline void copyPartPosition(PartTranslation *translation, ModelPart *part) {
    ModelPoint *position = &part->position;
    s32 x = position->x;
    s32 y = position->y;
    s32 z = position->z;

    translation->x = x;
    translation->y = y;
    translation->z = z;
}

static inline PartMatrix *makeAdjustedPartMatrix(RenderVehicle *owner, s32 slot, ModelPart *part) {
    PartMatrix *matrix;
    struct VehicleWheel *wheel;
    PartTranslation *translation;
    s32 x, y, z, verticalOffset;

    if (slot == 4) {
        wheel = &owner->base.wheels[3];
        matrix = PART_RESULT_MATRIX;
    } else {
        wheel = &owner->base.wheels[2];
        matrix = (PartMatrix *)0x1f8000c0;
    }
    x = part->position.x;
    y = part->position.y;
    verticalOffset = wheel->suspensionOffset;
    z = part->position.z;
    matrix->translation.x = x;
    translation = &matrix->translation;
    translation->y = y + verticalOffset;
    translation->z = z;
    setRotationMatrixX(wheel->spinAngle, (Matrix *)matrix);
    composePartWithBase(matrix);
    return matrix;
}

#endif
