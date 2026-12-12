#include "gte_vector.h"
#include "entity_spawn.h"
#include "transform_basis.h"

static inline void readColumn(TransformAxis *out, const s16 *column) {
    s32 x = column[0], y = column[3], z = column[6];
    out->x = x;
    out->y = y;
    out->z = z;
}

/* Keep the primary direction and rebuild the other two Q12 rotation columns. */
void orthonormalizeRotationColumns(Matrix *matrix, s32 primary, s32 secondary) {
    TransformAxis adjusted, perpendicular, direction;
    s16 *secondaryColumn, *primaryColumn, *remainingColumn;
    TransformAxis *adjustedAxis, *directionAxis;
    s32 remaining;

    switch (primary) {
    case 0:
        remaining = secondary == 1 ? 2 : 1;
        break;
    case 1:
        remaining = secondary == 0 ? 2 : 0;
        break;
    case 2:
        remaining = secondary == 0 ? 1 : 0;
        break;
    }
    secondaryColumn = matrix->m + secondary;
    primaryColumn = matrix->m + primary;
    adjustedAxis = &adjusted;
    readColumn(adjustedAxis, secondaryColumn);
    directionAxis = &direction;
    readColumn(directionAxis, primaryColumn);
    gteNormalizeVec16To16(&direction.x, &direction.x);
    gteCrossVec16Q12(&direction.x, &adjusted.x, &perpendicular.x);
    gteNormalizeVec16To16(&perpendicular.x, &perpendicular.x);
    gteCrossVec16Q12(&perpendicular.x, &direction.x, &adjusted.x);

    secondaryColumn[0] = adjusted.x;
    secondaryColumn[3] = adjusted.y;
    secondaryColumn[6] = adjusted.z;

    remainingColumn = matrix->m + remaining;
    remainingColumn[0] = perpendicular.x;
    remainingColumn[3] = perpendicular.y;
    remainingColumn[6] = perpendicular.z;

    primaryColumn[0] = direction.x;
    primaryColumn[3] = direction.y;
    primaryColumn[6] = direction.z;
}
