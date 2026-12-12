#include "psyq_matrix.h"
#include "grid_entity.h"


void drawGridEntity(GridEntity *grid, u32 *table, u8 **cursor, u8 *limit, Matrix *view) {
    Matrix transform;
    GridEntityConfig *config;

    PushMatrix();
    CompMatrix(view, &grid->matrix.transform, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);
    config = grid->config;
    drawGouraudMapPrimitives(config->primitives, config->primitiveCount, table, cursor, limit);
    PopMatrix();
}
