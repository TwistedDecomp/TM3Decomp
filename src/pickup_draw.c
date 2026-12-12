#include "psyq_matrix.h"
#include "common.h"
#include "effect_draw_depth.h"
#include "pickup_entity.h"
#include "effect_matrix.h"
#include "ordering_table.h"

TerrainGeometry *terrainGeometry;

extern s32 drawGouraudModel(TerrainModel *model, TerrainPolygon *polygons, MapVertex *vertices,
                          u32 *entry, u8 **cursor, u8 *limit);

void drawPickup(PickupEntity *item, u32 *table, u8 **cursor, u8 *limit, Matrix *view) {
    Matrix combined;
    s32 depth;

    if (item->pickup.state != PICKUP_AVAILABLE)
        return;
    {
        s32 *t = item->matrix.transform.t;
        s32 x = t[0], y = t[1], z = t[2];
        EffectPosition *scratch = (EffectPosition *)0x1F800000;
        scratch->x = x;
        scratch->y = y;
        scratch->z = z;
        depth = gteEffectDepth(scratch);
    }
    if (depth < 21)
        return;
    depth >>= 2;
    if (depth >= orderingTableBucketCount)
        depth = orderingTableBucketCount - 1;
    PushMatrix();
    {
        Matrix *model = &item->matrix.transform;
        setRotationMatrixY(item->angle, model);
        CompMatrix(view, model, &combined);
    }
    SetRotMatrix(&combined);
    SetTransMatrix(&combined);
    drawGouraudModel(item->model, terrainGeometry->polygons, terrainGeometry->vertices,
                  &table[depth], cursor, limit);
    PopMatrix();
}
