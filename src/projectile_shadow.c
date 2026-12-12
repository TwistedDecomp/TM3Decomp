#include "psyq_matrix.h"
#include "map_collision.h"
#include "projectile_tuning.h"
#include "vehicle_projectile.h"
#include "animated_effect.h"

void drawProjectileShadow(VehicleEffect *effect, u32 *orderingTable, u8 **cursor, u8 *limit, Matrix *view) {
    EffectOffset local[4], world[4];
    EffectOffset *corners;
    const EffectPosition *center;
    s32 i, variant = effect->variant;

    local[0].position.x = -(s32)projectileShadowRearWidth[variant] / 2;
    local[2].position.x = -(s32)projectileShadowFrontWidth[variant] / 2;
    local[1].position.x = projectileShadowRearWidth[variant] / 2;
    local[3].position.x = projectileShadowFrontWidth[variant] / 2;
    local[0].position.z = local[1].position.z = -(s32)projectileShadowLength[variant] / 2;
    local[2].position.z = local[3].position.z = projectileShadowLength[variant] / 2;
    local[0].position.y = local[1].position.y = local[2].position.y = local[3].position.y = 0;
    PushMatrix();
    center = &effect->current;
    i = 0;
nextCorner:
    {
        EffectPosition *point;
        corners = world;
        point = &corners[i].position;
        ApplyMatrixSV(&effect->transform, (const TransformAxis *)&local[i], (TransformAxis *)point);
        {
            s32 x = point->x, y = point->y, z = point->z;
            s32 cx = effect->current.x, cy = center->y, cz = center->z;
            x += cx;
            y += cy;
            z += cz;
            point->x = x;
            point->y = y;
            point->z = z;
            point->y = traceMapGroundHeight(point->x, point->y, point->z);
        }
    }
    if (++i < 4)
        goto nextCorner;
    PopMatrix();
    drawFlatQuad(corners, 0x101010, orderingTable, cursor, 4, limit, 0x60);
}
