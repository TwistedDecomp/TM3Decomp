#include "model_parts.h"

static inline s32 absoluteCoordinate(s32 value) {
    s32 sign = value >> 31;
    return (value ^ sign) - sign;
}

void measureVehicleWheelPart(PartModel *model, s32 kind, s16 *radius, s16 *width) {
    ModelPart *range;
    const ModelVertex *vertex;
    const ModelVertex *first;
    s32 i;
    s32 magnitude;

    *radius = 0;
    *width = 0;
    range = findVehicleModelPart(model, CAR_DETAIL_HIGH, kind);
    if (range == 0) {
        return;
    }

    first = &model->vertices[CAR_DETAIL_HIGH][range->geometry[MODEL_GEOMETRY].firstVertex];
    i = 0;
    if (range->geometry[MODEL_GEOMETRY].vertexCount > 0) {
        vertex = first;
        do {
            magnitude = absoluteCoordinate(vertex->z);
            if (*radius < magnitude) *radius = magnitude;

            magnitude = absoluteCoordinate(vertex->y);
            if (*radius < magnitude) *radius = magnitude;

            magnitude = absoluteCoordinate(vertex->x);
            if (*width < magnitude) *width = magnitude;

            vertex++;
            i++;
        } while (i < range->geometry[MODEL_GEOMETRY].vertexCount);
    }
    *width *= 2;
}
