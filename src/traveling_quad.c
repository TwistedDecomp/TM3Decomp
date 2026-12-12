#include "impact_positions.h"
#include "psyq_matrix.h"
#include "traveling_quad.h"

void drawTravelingQuad(struct Entity *entity, u32 *orderingTable, u8 **cursor, u8 *limit, Matrix *view) {
    TravelingQuad *quad = (TravelingQuad *)entity;
    EffectPosition center;
    Matrix transform;
    MapVertex corners[4];
    s32 halfHeight;

    /* Retail copies the entity position here. The draw never reads center. */
    copyPosition(&center, entity);
    PushMatrix();
    CompMatrix(view, &quad->matrix, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);
    corners[0].x = corners[2].x = -(s32)quad->width / 2;
    corners[1].x = corners[3].x = quad->width / 2;
    corners[0].y = corners[1].y = -(s32)quad->height / 2;
    halfHeight = quad->height / 2;
    corners[0].z = corners[1].z = corners[2].z = corners[3].z = 0;
    corners[2].y = corners[3].y = halfHeight;
    drawTexturedQuad(corners, quad->color, quad->texture, orderingTable, cursor, 1, limit, 64);
    PopMatrix();
}
