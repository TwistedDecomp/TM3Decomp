#include "psyq_matrix.h"
#include "moving_map_sprite.h"
#include "gte_macros.h"
#include "textured_quad.h"
#include "ordering_table.h"
#include "effect_matrix.h"

void drawMovingMapSprite(MovingMapSprite *sprite, u32 *table, u8 **cursor, u8 *limit) {
    MapVertex corners[4];
    Matrix matrix;
    TexturedQuad *packet;
    s32 flags, depth;

    if ((u32)*cursor + sizeof(TexturedQuad) >= (u32)limit)
        return;
    PushMatrix();
    corners[0].x = corners[2].x = -sprite->width / 32;
    corners[1].x = corners[3].x = sprite->width / 32;
    corners[0].y = corners[1].y = -sprite->height / 16;
    corners[0].z = corners[1].z = corners[2].z = corners[3].z = 0;
    corners[2].y = corners[3].y = 0;
    setIdentityRotationMatrix(&matrix);
    RotTrans((const TransformAxis *)&sprite->position, (GteVector *)matrix.t, &flags);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);

    packet = (TexturedQuad *)*cursor;
    gte_ldv3_contiguous(corners);
    gte_rtpt();
    packet->vertex[0].texture.word = sprite->appearance.packet.texture.uv0Clut;
    packet->vertex[1].texture.word = sprite->appearance.packet.texture.uv1Page;
    gte_stsxy3(&packet->vertex[0].screen, &packet->vertex[1].screen, &packet->vertex[2].screen);
    gte_stsz3(depth);
    gte_ldv0(corners + 3);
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
            packet->command.color = sprite->appearance.packet.color;
            *(u32 *)packet = (table[depth] & 0xFFFFFF) | (9 << 24);
            table[depth] = (u32)packet & 0xFFFFFF;
            packet++;
        }
    }
    PopMatrix();
    *cursor = (u8 *)packet;
}
