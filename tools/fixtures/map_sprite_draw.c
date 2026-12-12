#include "gte_vector.h"
#include "ordering_table.h"
#include "map_sprite.h"
#include "effect_draw_depth.h"
#include "textured_quad.h"
#include "map_sprite_appearance.h"
#include "gte_macros.h"

static inline void linkModelPacket(u32 *head, u32 *packet, u8 length) {
    *packet = (*head & 0x00FFFFFF) | ((u32)length << 24);
    *head = (u32)packet & 0x00FFFFFF;
}

void drawMapSprite(MapSprite *sprite, u32 *table, u8 **cursor, u8 *limit, const Matrix *view) {
    MapVertex corners[4];
    /*
     * Unused 32-byte local at 48..79($sp): matches the exact `Matrix matrix;`
     * slot of adjacent billboard siblings drawMovingMapSprite (0x80039750) and
     * drawFallingMapSprite (0x80039DE8), where the world-space path diverges by
     * using `view->m[0]` / `view->m[2]` instead of pushing a local matrix.
     * Held out of C/C+GTE credit because zero retail instructions touch
     * 48..79($sp) and retail lacks debug symbols to confirm the local independently.
     */
    Matrix matrix;
    TransformAxis axis;
    TexturedQuad *packet;
    s32 dx, dz;
    s32 depth;

    if ((u32)*cursor + sizeof(TexturedQuad) >= (u32)limit)
        return;
    {
        EffectPosition *axisPos = (EffectPosition *)&axis;
        setEffectPosition(axisPos, view->m[0], 0, view->m[2]);
        gteNormalizeVec16To16(&axis.x, &axis.x);
    }
    dx = (axis.x * (sprite->width / 32)) >> 12;
    dz = (axis.z * (sprite->width / 32)) >> 12;
    corners[0].x = corners[2].x = sprite->position.x - dx;
    corners[1].x = corners[3].x = sprite->position.x + dx;
    corners[0].y = corners[1].y = sprite->position.y - sprite->height / 16;
    corners[2].y = corners[3].y = sprite->position.y;
    corners[0].z = corners[2].z = sprite->position.z - dz;
    corners[1].z = corners[3].z = sprite->position.z + dz;

    packet = (TexturedQuad *)*cursor;
    gte_ldv3_contiguous(corners);
    gte_rtpt();
    packet->vertex[0].texture.word = sprite->appearance.packet.texture.uv0Clut;
    packet->vertex[1].texture.word = sprite->appearance.packet.texture.uv1Page;
    gte_stsxy0(&packet->vertex[0].screen);
    gte_stsxy1(&packet->vertex[1].screen);
    gte_stsxy2(&packet->vertex[2].screen);
    gte_stsz(depth);
    gte_ldv0(&corners[3]);
    gte_rtps();
    packet->vertex[2].texture.halves.uv = sprite->appearance.packet.texture.uv2;
    packet->vertex[3].texture.halves.uv = sprite->appearance.packet.texture.uv3;
    if (depth > 0) {
        gte_stsxy(&packet->vertex[3].screen);
        depth >>= 2;
        depth -= 24;
        if (depth < 0)
            depth = 0;
        if (depth < orderingTableBucketCount) {
            u32 color = sprite->appearance.packet.color;
            packet->tag.length = 9;
            packet->command.color = color;
            packet->command.bytes.code = 0x2C;
            linkModelPacket(&table[depth], (u32 *)packet, 9);
            packet++;
        }
    }
    *cursor = (u8 *)packet;
}
