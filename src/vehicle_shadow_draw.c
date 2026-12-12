#include "psyq_matrix.h"
#include "battle_state.h"
#include "map_collision.h"
#include "vehicle_health.h"
#include "gpu_draw_mode.h"
#include "gpu_tag.h"
#include "gte_long_vector.h"
#include "gte_macros.h"

extern const u8 vehicleShadowCorners[3][4][4];

typedef struct {
    u32 tag, color;
    s32 screen[4];
} ShadowQuad;

/* Statement macro whose loop notes weight vehicle ($s3) above corners ($s4)
 * during PsyQ GCC 2.8.1 global register allocation. */
#define SHADOW_SHADE(out, vehicle) \
    do { \
        do { \
            (out) = (vehicle)->renderShade >> 3; \
        } while (0); \
    } while (0)

static inline s32 iabs(s32 x) {
    s32 s = x >> 31;
    return (x ^ s) - s;
}

static inline void loadShadowMatrix(const Matrix *matrix) {
    const volatile u32 *m = (const volatile u32 *)matrix;
    u32 r0 = m[0], r1 = m[1], r2 = m[2], r3 = m[3];
    gte_ldR11R12(r0);
    gte_ldR13R21(r1);
    gte_ldR22R23(r2);
    gte_ldR31R32(r3);
    {
        u32 r4 = m[4], r5 = m[5], r6 = m[6], r7 = m[7];
        gte_ldR33(r4);
        gte_ldTRX(r5);
        gte_ldTRY(r6);
        gte_ldTRZ(r7);
    }
}

void drawVehicleShadow(VehicleVitals *vehicle, u32 *entry, u8 **cursor, u8 *limit, Matrix *view) {
    u8 *ptr = *cursor;
    const u8 *corners;
    ModelVertex world[4];
    Matrix scaled;
    TransformVector scale;
    s32 i, cue, flags;
    u32 shade;
    u32 color;

    if ((u32)ptr + sizeof(ShadowQuad) + sizeof(DrawModePacket) >= (u32)limit)
        return;

    {
        s32 largest = 0, secondLargest = 0;
        u32 first = 0, second, axis;

        for (axis = 0; axis < 3; ++axis) {
            s32 component = *(s16 *)((u8 *)&vehicle->transform.m[3] + axis * 2);
            s32 magnitude = iabs(component);
            if (magnitude > largest) {
                secondLargest = largest;
                largest = magnitude;
                second = first;
                first = axis;
                if (component < 0)
                    first += 3;
            } else if (magnitude > secondLargest) {
                secondLargest = magnitude;
                second = axis;
                if (component < 0)
                    second += 3;
            }
        }
        if (first >= 3) {
            first -= 3;
            if (second >= 3)
                second -= 3;
            else
                second += 3;
        }
        if (first < second) {
            if (second >= 3 && first < second - 3)
                --second;
            --second;
        }
        corners = vehicleShadowCorners[first][second];
    }

    if (vehicle->recoveryTimer == 0) {
        gte_SetRotTransMatrix(&vehicle->transform);
    } else {
        TransformVector *sp = &scale;
        s32 s;
        scaled = vehicle->transform;
        s = (iabs(vehicle->recoveryTimer - 6) << 12) / 6;
        sp->x = s;
        sp->y = s;
        sp->z = s;
        ScaleMatrix(&scaled, sp);
        gte_SetRotTransMatrix(&scaled);
    }

    for (i = 0; i < 4; ++i) {
        s32 x, z;
        gte_ldv0(&vehicle->bounds.corners[corners[i]]);
        gte_rtv0tr();
        gte_stlvnl0(x);
        gte_stlvnl2(z);
        world[i].x = x;
        world[i].z = z;
    }
    for (i = 0; i < 4; ++i) {
        s32 idx = corners[i];
        world[i].y = traceMapGroundHeight(vehicle->contacts[idx].transformed.x,
                                   vehicle->contacts[idx].transformed.y,
                                   vehicle->contacts[idx].transformed.z);
    }

    SHADOW_SHADE(shade, vehicle);
    color = shade | (shade << 8) | (shade << 16) | 0x2a000000;
    loadShadowMatrix(view);
    RotTransPers4(&world[0], &world[1], &world[2], &world[3],
                  &((ShadowQuad *)ptr)->screen[0], &((ShadowQuad *)ptr)->screen[1],
                  &((ShadowQuad *)ptr)->screen[2], &((ShadowQuad *)ptr)->screen[3],
                  &cue, &flags);
    ((ShadowQuad *)ptr)->color = color;
    ((ShadowQuad *)ptr)->tag = 0x05000000 | (*entry & 0xffffff);
    *entry = (u32)ptr & 0xffffff;
    ptr += sizeof(ShadowQuad);
    ((DrawModePacket *)ptr)->length = 1;
    ((DrawModePacket *)ptr)->command = drawModeCommand(0, gBattleState.options.drawDither, 0);
    gpuLinkPacket((GpuTag *)entry, (GpuTag *)ptr);
    ptr += sizeof(DrawModePacket);
    *cursor = ptr;
}
