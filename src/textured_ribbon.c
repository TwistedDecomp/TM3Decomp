#include "effect_model.h"
#include "psyq_matrix.h"
#include "textured_quad.h"
#include "ribbon_effect.h"


#define SET_CORNER(out, X, Y, Z) { \
    MapVertex *dest = (out); \
    s32 x = (X), y = (Y), z = (Z); \
    dest->x = x; \
    dest->y = y; \
    dest->z = z; \
}

void drawTexturedRibbon(RibbonEffect *effect, u32 *orderingTable, u8 **cursor, u8 *limit,
                   Matrix *view) {
    Matrix combined;
    MapVertex corners[4];
    s32 i;

    PushMatrix();
    CompMatrix(view, &effect->transform, &combined);
    SetRotMatrix(&combined);
    SetTransMatrix(&combined);

    for (i = 1; i < effect->pointCount; ++i) {
        MapVertex *start = &effect->points[i - 1];

        SET_CORNER(&corners[0], start->x, start->y, start->z);
        if (i == 1) {
            SET_CORNER(&corners[1], corners[0].x, corners[0].y, corners[0].z);
        } else {
            SET_CORNER(&corners[1], corners[0].x + 32, corners[0].y, corners[0].z);
        }
        SET_CORNER(&corners[2], effect->points[i].x, effect->points[i].y, effect->points[i].z);
        SET_CORNER(&corners[3], corners[2].x + 32, corners[2].y, corners[2].z);
        drawTexturedQuad(corners, 0x808080, terrainRenderData->sets[3].frames[0].texture, orderingTable, cursor,
                         1, limit, 200);
    }
    PopMatrix();
}
