#include "entity_spawn.h"

void orthonormalizeFromForwardAxis(Matrix *matrix) {
    orthonormalizeRotationColumns(matrix, 2, 0);
}
