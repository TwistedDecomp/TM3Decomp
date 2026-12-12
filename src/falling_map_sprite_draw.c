#include "map_sprite_projection.h"
#include "falling_map_sprite.h"
#include "ordering_table.h"

void drawFallingMapSprite(FallingMapSprite *sprite, u32 *table, u8 **cursor, u8 *limit) {
    MapVertex corners[4];
    TexturedQuad *packet;
    s32 depth;

    if ((u32)*cursor + sizeof(TexturedQuad) >= (u32)limit)
        return;
    PROJECT_MAP_SPRITE(MAP_SPRITE_BILLBOARD, &sprite->position, corners, packet, cursor,
                       SET_MAP_BILLBOARD_CORNERS(corners, sprite, 2, 1));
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
