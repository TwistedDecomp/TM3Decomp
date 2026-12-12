#include "gte_vector.h"
#include "octagonal_distance.h"
#include "ordering_table.h"
#include "vehicle_render.h"
#include "psyq_matrix.h"
#include "player_view.h"
#include "effect_model.h"
#include "gte_long_vector.h"
#include "gte_macros.h"

#define SCRATCH_SVECTOR ((ModelVertex *)0x1F800000)
#define SCRATCH_VECTOR  ((s32 *)0x1F800000)
#define SCRATCH_INV_MAT ((Matrix *)0x1F800008)
#define SCRATCH_MATRIX  ((Matrix *)0x1F800080)

extern s32 drawingPlayerIndex;
extern void drawVehicleShadow(VehicleVitals *, u32 *, u8 **, u8 *, Matrix *);
extern void drawBillboardQuadInBucket(void *, s32, s32, u32, const QuadTexture *,
                          u32 *, u8 **, s32, u8 *);

static inline s32 vehicleDrawDepth(const void *point) {
    s32 z;
    gte_ldv0_m(point);
    gte_rtv0tr();
    gte_stlvnl2(z);
    return z;
}

static inline u8 partOrderIndex(s32 dx, s32 dy, s32 dz) {
    u8 index = dy >= 0 ? 8 : 0;
    if (dz > 2048)
        index |= 2;
    else if (dz <= -2048)
        index |= 6;
    else if (dz < 0)
        index |= 4;
    if (dx < 0)
        index |= 1;
    return index;
}

void drawVehicle(RenderVehicle *vehicle, u32 *table, u8 **cursor, u8 *limit, Matrix *view) {
    s32 bucket, distance, level;
    DrawVehicleParts *draw;

    if ((playerViews[drawingPlayerIndex].viewMode == CAMERA_IN_CAR &&
         playerViews[drawingPlayerIndex].selectedEntity == (struct BattleVehicle *)vehicle) ||
        (vehicle->base.invisibilityFrames && !vehicle->base.frozenFrames &&
         playerViews[drawingPlayerIndex].selectedEntity != (struct BattleVehicle *)vehicle))
        return;

    {
        s32 *t = vehicle->base.transform.t;
        s32 x = t[0], y = t[1], z = t[2];
        ModelVertex *pt = SCRATCH_SVECTOR;
        pt->x = x;
        pt->y = y;
        pt->z = z;
        bucket = vehicleDrawDepth(pt);
    }
    if (bucket <= 0)
        return;

    bucket >>= 4;
    bucket <<= 2;
    bucket -= 96;
    if (bucket < 0)
        bucket = 0;
    else if (bucket >= orderingTableBucketCount)
        bucket = orderingTableBucketCount - 1;

    if (vehicle->muzzleFlash.visible) {
        s32 originDepth = vehicleDrawDepth(&vehicle->muzzleFlash);
        s32 billboardBucket;
        {
            ModelVertex *pt = SCRATCH_SVECTOR;
            s32 bx = vehicle->muzzleFlash.position.x + vehicle->base.transform.m[2] / 64;
            s32 by = vehicle->muzzleFlash.position.y + vehicle->base.transform.m[5] / 64;
            s32 bz = vehicle->muzzleFlash.position.z + vehicle->base.transform.m[8] / 64;
            pt->y = by;
            pt->z = bz;
            {
                const volatile u32 *vp = (const volatile u32 *)SCRATCH_SVECTOR;
                pt->x = bx;
                gte_ldv0_m(vp);
                gte_rtv0tr();
                gte_stlvnl2(billboardBucket);
            }
        }
        {
            s32 behind = originDepth < billboardBucket;
            billboardBucket = bucket;
            if (behind) {
                if (++billboardBucket >= orderingTableBucketCount)
                    billboardBucket = orderingTableBucketCount - 1;
            }
        }
        drawBillboardQuadInBucket(&vehicle->muzzleFlash,
                      terrainRenderData->sets[6].width / 4,
                      terrainRenderData->sets[6].height / 4,
                      0x404040,
                      terrainRenderData->sets[6].frames[0].texture,
                      &table[billboardBucket], cursor, 1, limit);
    }

    table += bucket;
    {
        s32 *t = vehicle->base.transform.t;
        s32 dx = t[0];
        s32 dy = t[1];
        s32 dz = t[2];
        TransformVector *camPos = &playerViews[drawingPlayerIndex].position;
        s32 *sv = SCRATCH_VECTOR;
        dx -= camPos->x;
        dy -= camPos->y;
        dz -= camPos->z;
        sv[0] = dx;
        sv[1] = dy;
        sv[2] = dz;
        distance = approximateDistance3D(dx, dy, dz);
    }
    if (distance < 2048)
        level = CAR_DETAIL_HIGH;
    else if (distance < 8192)
        level = CAR_DETAIL_MEDIUM;
    else
        level = CAR_DETAIL_LOW;

    PushMatrix();
    if (!vehicle->base.recoveryTimer) {
        CompMatrix(view, &vehicle->base.transform, SCRATCH_MATRIX);
    } else {
        TransformVector scale;
        TransformVector *sp = &scale;
        s32 d, mask, s;
        *SCRATCH_MATRIX = vehicle->base.transform;
        d = vehicle->base.recoveryTimer - 6;
        mask = d >> 31;
        s = (((d ^ mask) - mask) << 12) / 6;
        scale.x = s;
        sp->y = s;
        sp->z = s;
        ScaleMatrix(SCRATCH_MATRIX, sp);
        CompMatrix(view, SCRATCH_MATRIX, SCRATCH_MATRIX);
    }

    {
        u32 shade = 0;
        u32 base;
        s32 i;
        for (i = 3; i >= 0; i--) {
            shade += sampleMapShade(vehicle->base.contacts[i].transformed.x,
                                    vehicle->base.contacts[i].transformed.z);
        }
        shade = shade * 255 / 60;
        base = (shade * 2048 + 2048) >> 12;
        shade = base + ((vehicle->base.renderShadeAdjustment * base + 2048) >> 12);
        if (shade < 32) {
            shade = 32;
        } else if (shade > 140) {
            shade = 140;
        }
        vehicle->base.renderShade = shade;
    }

    if (!vehicle->base.frozenFrames) {
        draw = drawVehicleParts;
    } else if (!vehicle->base.invisibilityFrames ||
               playerViews[drawingPlayerIndex].selectedEntity == (struct BattleVehicle *)vehicle) {
        draw = drawVehicleIceShell;
    } else {
        draw = drawVehicleOverlay;
    }

    if (level == CAR_DETAIL_LOW) {
        draw(vehicle->base.model.partOrders[level], table, cursor, limit, vehicle, level);
    } else {
        s32 dx, dy, dz;
        u8 index;
        gteNormalizeVec32To16(SCRATCH_VECTOR, &SCRATCH_SVECTOR->x);
        TransposeMatrix(&vehicle->base.transform, SCRATCH_INV_MAT);
        {
            const volatile u32 *m = (const volatile u32 *)SCRATCH_INV_MAT;
            u32 r0 = m[0], r1 = m[1], r2 = m[2], r3 = m[3], r4 = m[4];
            gte_ldR11R12(r0);
            gte_ldR13R21(r1);
            gte_ldR22R23(r2);
            gte_ldR31R32(r3);
            gte_ldR33(r4);
        }
        {
            ModelVertex *pt = SCRATCH_SVECTOR;
            gte_ldv0_m(pt);
        }
        gte_rtv0();
        gte_stlvnl0(dx);
        gte_stlvnl1(dy);
        gte_stlvnl2(dz);
        index = partOrderIndex(dx, dy, dz);
        draw(vehicle->base.model.partOrders[level] +
                 index * (vehicle->base.model.lists[level]->count + 1u),
             table, cursor, limit, vehicle, level);
        if (level == CAR_DETAIL_HIGH)
            drawVehicleShadow(&vehicle->base, table, cursor, limit, view);
    }
    PopMatrix();
}
