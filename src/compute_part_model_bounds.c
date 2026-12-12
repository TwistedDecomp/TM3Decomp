#include "model_parts.h"

static inline void setPoint(ModelPoint *point, s32 x, s32 y, s32 z) {
    point->x = x;
    point->y = y;
    point->z = z;
}

void computePartModelBounds(PartModel *model, ModelPoint *minimum, ModelPoint *maximum) {
    s32 i, j;
    ModelPoint point;

    setPoint(minimum, 9999, 9999, 9999);
    setPoint(maximum, -9999, -9999, -9999);
    for (i = 0; i < model->lists[0]->count; i++) {
        ModelPart *part = &model->lists[0]->parts[i];
        ModelVertex *vertex = &model->vertices[CAR_DETAIL_HIGH][part->geometry[MODEL_GEOMETRY].firstVertex];

        for (j = 0; j < part->geometry[MODEL_GEOMETRY].vertexCount; j++) {
            s32 x = vertex[j].x;
            s32 y = vertex[j].y;
            s32 z = vertex[j].z;

            setPoint(&point, x, y, z);
            if (part->usePartPosition) {
                ModelPoint *offset = &part->position;
                setPoint(&point, x + offset->x, y + offset->y, z + offset->z);
            }

            if (point.x < minimum->x) minimum->x = point.x;
            if (point.y < minimum->y) minimum->y = point.y;
            if (point.z < minimum->z) minimum->z = point.z;
            if (point.x > maximum->x) maximum->x = point.x;
            if (point.y > maximum->y) maximum->y = point.y;
            if (point.z > maximum->z) maximum->z = point.z;
        }
    }
}
