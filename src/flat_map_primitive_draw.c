#include "ordering_table.h"
#include "map_primitive.h"
#include "textured_quad.h"
#include "gte_macros.h"

void drawFlatMapPrimitives(const FlatMapPrimitive *primitives, s32 count, u32 *table,
                   u8 **cursor, u8 *limit) {
    s32 i;
    s32 depth;

    for (i = 0; i < count; i++, primitives++) {
        const QuadTexture *tex;
        u8 code;
        s32 area;

        if ((u32)*cursor + sizeof(TexturedQuad) >= (u32)limit)
            return;
        code = primitives->color.bytes.code;
        tex = primitives->texture;
        if (code == 0x24) {
            gte_ldv3_pairs(primitives->vertices);
            ((TexturedQuad *)*cursor)->vertex[0].texture.word = tex->uv0Clut;
            gte_rtpt();
            ((TexturedQuad *)*cursor)->vertex[1].texture.word = tex->uv1Page;
            gte_stsz1_p(&depth);
            gte_nclip();
            ((TexturedQuad *)*cursor)->vertex[2].texture.halves.uv = tex->uv2;
            gte_stopz(area);
            if (!(*(const u16 *)&primitives->vertices[0].pad) && area <= 0)
                continue;
            if (depth <= 0)
                continue;
            ((TexturedQuad *)*cursor)->command.color = primitives->color.word;
            gte_stsxy3_ft(*cursor);
            depth >>= 2;
            if (depth >= orderingTableBucketCount)
                depth = orderingTableBucketCount - 1;
            {
                u32 *ot = (u32 *)((depth << 2) + (u32)table);
                *(u32 *)*cursor = (*ot & 0xFFFFFF) | (7 << 24);
                *ot = (u32)*cursor & 0xFFFFFF;
            }
            *cursor += sizeof(TexturedTriangle);
        } else if (code == 0x2C) {
            gte_ldv3_pairs(primitives->vertices);
            ((TexturedQuad *)*cursor)->vertex[0].texture.word = tex->uv0Clut;
            gte_rtpt();
            ((TexturedQuad *)*cursor)->vertex[1].texture.word = tex->uv1Page;
            gte_stsz1_p(&depth);
            gte_stsxy3_ft(*cursor);
            gte_nclip();
            ((TexturedQuad *)*cursor)->vertex[2].texture.halves.uv = tex->uv2;
            ((TexturedQuad *)*cursor)->vertex[3].texture.halves.uv = tex->uv3;
            gte_stopz(area);
            if (!(*(const u16 *)&primitives->vertices[0].pad) && area <= 0)
                continue;
            if (depth <= 0)
                continue;
            gte_ldv0(primitives->vertices + 3);
            ((TexturedQuad *)*cursor)->command.color = primitives->color.word;
            gte_rtpt();
            depth >>= 2;
            if (depth >= orderingTableBucketCount)
                depth = orderingTableBucketCount - 1;
            gte_stsxy0(&((TexturedQuad *)*cursor)->vertex[3].screen);
            {
                u32 *ot = (u32 *)((depth << 2) + (u32)table);
                *(u32 *)*cursor = (*ot & 0xFFFFFF) | (9 << 24);
                *ot = (u32)*cursor & 0xFFFFFF;
            }
            *cursor += sizeof(TexturedQuad);
        }
    }
}
