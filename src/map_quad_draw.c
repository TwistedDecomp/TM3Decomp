#include "ordering_table.h"
#include "textured_quad.h"
#include "map_sprite_appearance.h"
#include "map_effect.h"
#include "map_quad.h"
#include "gte_macros.h"

void drawMapQuad(MapQuad *quad, u32 *table, u8 **cursor, u8 *limit) {
    GouraudTexturedQuad *packet = (GouraudTexturedQuad *)*cursor;
    MapSpriteFrame *frame;
    TextureWord tex;
    s32 bucket, z3;

    if ((u32)(packet + 1) >= (u32)limit)
        return;

    gte_ldv3_contiguous(quad->corners);
    packet->tag.length = 12;
    packet->vertex[0].command.bytes.code = 0x3C;
    gte_rtpt();

    {
        s32 value = mapMaterials[quad->variant].quadFrame;
        value <<= 3;
        frame = (MapSpriteFrame *)((u8 *)mapSpriteFrames + value);
        value = frame->page;
        packet->vertex[1].texture.halves.page = value;
        value = frame->clut;
        packet->vertex[0].texture.halves.page = value;
        value = frame->left;
        packet->vertex[0].texture.bytes.u = value;
        value = frame->top;
        packet->vertex[0].texture.bytes.v = value;
        value = frame->right;
        packet->vertex[1].texture.bytes.u = value;
        value = frame->top;
        packet->vertex[1].texture.bytes.v = value;
        value = frame->left;
        packet->vertex[2].texture.bytes.u = value;
        value = frame->bottom;
        packet->vertex[2].texture.bytes.v = value;
        value = frame->right;
        packet->vertex[3].texture.bytes.u = value;
        tex.bytes.v = frame->bottom;
        packet->vertex[3].texture.bytes.v = tex.bytes.v;
    }

    packet->vertex[0].command.rgb[0] = quad->topShade;
    packet->vertex[0].command.rgb[1] = quad->topShade;
    packet->vertex[0].command.rgb[2] = quad->topShade;
    packet->vertex[1].command.rgb[0] = quad->topShade;
    packet->vertex[1].command.rgb[1] = quad->topShade;
    packet->vertex[1].command.rgb[2] = quad->topShade;
    packet->vertex[2].command.rgb[0] = quad->bottomShade;
    packet->vertex[2].command.rgb[1] = quad->bottomShade;
    packet->vertex[2].command.rgb[2] = quad->bottomShade;
    packet->vertex[3].command.rgb[0] = quad->bottomShade;
    packet->vertex[3].command.rgb[1] = quad->bottomShade;
    packet->vertex[3].command.rgb[2] = quad->bottomShade;

    gte_stsxy3(&packet->vertex[0].screen, &packet->vertex[1].screen, &packet->vertex[2].screen);
    gte_stsz1(bucket);
    gte_stsz3(z3);
    gte_ldv0(quad->corners + 3);
    gte_rtps();
    {
        s32 diff = bucket - z3;
        bucket = diff & (diff >> 31);
    }
    bucket += z3;
    bucket -= 64;
    bucket >>= 2;
    if (bucket > 0) {
        if (bucket >= orderingTableBucketCount)
            bucket = orderingTableBucketCount - 1;
        gte_stsxy(&packet->vertex[3].screen);
        *(u32 *)packet = (table[bucket] & 0xFFFFFF) | (12 << 24);
        table[bucket] = (u32)packet & 0xFFFFFF;
        *cursor = (u8 *)(packet + 1);
    }
}
