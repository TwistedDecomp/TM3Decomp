#include "player_view.h"
#include "gte_long_vector.h"

static inline void setRow(s16 *row, s32 x, s32 y, s32 z) {
    row[0] = x;
    row[1] = y;
    row[2] = z;
}

static inline void setNegatedPosition(TransformVector *vector, s32 x, s32 y, s32 z) {
    vector->x = 0u - (u32)x;
    vector->y = 0u - (u32)y;
    vector->z = 0u - (u32)z;
}

void buildPlayerViewMatrix(PlayerView *camera) {
    TransformVector offset;
    Matrix *matrix = &camera->view;
    TransformAxis *axis;
    s32 x, y, z;

    axis = &camera->right;
    x = axis->x;
    z = axis->z;
    matrix->m[0] = x;
    y = axis->y;
    matrix->m[2] = z;
    matrix->m[1] = y;

    axis = &camera->up;
    setRow(&matrix->m[3], axis->x, axis->y, axis->z);
    axis = &camera->forward;
    setRow(&matrix->m[6], axis->x, axis->y, axis->z);

    setNegatedPosition(&offset, camera->position.x, camera->position.y,
              camera->position.z);
    ApplyMatrixLV(matrix, &offset, (TransformVector *)matrix->t);
}
