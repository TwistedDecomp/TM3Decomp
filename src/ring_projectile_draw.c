#include "psyq_matrix.h"
#include "common.h"
#include "effect_draw_depth.h"
#include "vehicle_effect_trail.h"
#include "model_parts.h"

extern s32 orderingTableBucketCount;
extern s32 drawTexturedModelPart(PartModel *owner, s32 partIndex, u32 *entry, u8 **cursor, u8 *limit);

void drawRingProjectile(VehicleEffect *effect, u32 *table, u8 **cursor, u8 *limit, Matrix *view) {
    Matrix combined;
    s32 depth;

    if (effect->countdown)
        return;
    depth = gteEffectDepth(&effect->current);
    PushMatrix();
    CompMatrix(view, &effect->transform, &combined);
    SetRotMatrix(&combined);
    SetTransMatrix(&combined);
    {
        PartModel *owner = (PartModel *)effect->owner;
        if (depth > 0) {
            depth >>= 2;
            if (depth >= orderingTableBucketCount)
                depth = orderingTableBucketCount - 1;
            drawTexturedModelPart(owner, effect->partIndex,
                          &table[depth], cursor, limit);
        }
    }
    PopMatrix();
    if (effect->drawShadow)
        drawProjectileShadow(effect, table, cursor, limit, view);
}
