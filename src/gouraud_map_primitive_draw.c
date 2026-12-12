#include "field_offset.h"
#include "ordering_table.h"
#include "map_primitive.h"
#include "textured_quad.h"
#include "gte_macros.h"

void drawGouraudMapPrimitives(const GouraudMapPrimitive *primitives, s32 count, u32 *table,
                   u8 **cursor, u8 *limit) {
    s32 i;
    s32 depth;

    for (i = 0; i < count; i++, primitives++) {
        const QuadTexture *tex;
        u8 code;
        s32 area;

        if ((u32)*cursor + sizeof(GouraudTexturedQuad) >= (u32)limit)
            return;
        code = primitives->colors[0].bytes.code;
        tex = primitives->texture;
        if (code == 0x34) {
            gte_ldv3_six(primitives->vertices);
            ((GouraudTexturedTriangle *)*cursor)->vertex[0].texture.word = tex->uv0Clut;
            gte_rtpt();
            ((GouraudTexturedTriangle *)*cursor)->vertex[1].texture.word = tex->uv1Page;
            gte_stsz1_p(&depth);
            gte_nclip();
            ((GouraudTexturedTriangle *)*cursor)->vertex[2].texture.halves.uv = tex->uv2;
            gte_stopz(area);
            if (!(*(const u8 *)&primitives->vertices[0].pad) && area <= 0)
                continue;
            if (depth <= 0)
                continue;
            ((GouraudTexturedTriangle *)*cursor)->vertex[0].command.word = primitives->colors[0].word;
            ((GouraudTexturedTriangle *)*cursor)->vertex[1].command.word = primitives->colors[1].word;
            ((GouraudTexturedTriangle *)*cursor)->vertex[2].command.word = primitives->colors[2].word;
            gte_stsxy3_gt(*cursor);
            depth >>= 2;
            if (depth >= orderingTableBucketCount)
                depth = orderingTableBucketCount - 1;
            {
                u32 *ot = (u32 *)((depth << 2) + (u32)table);
                *(u32 *)*cursor = (*ot & 0xFFFFFF) | (9 << 24);
                *ot = (u32)*cursor & 0xFFFFFF;
            }
            *cursor += sizeof(GouraudTexturedTriangle);
        } else if (code == 0x3C) {
            gte_ldv3_six(primitives->vertices);
            ((GouraudTexturedQuad *)*cursor)->vertex[0].texture.word = tex->uv0Clut;
            gte_rtpt();
            ((GouraudTexturedQuad *)*cursor)->vertex[1].texture.word = tex->uv1Page;
            gte_stsz1_p(&depth);
            gte_stsxy3_gt(*cursor);
            gte_nclip();
            ((GouraudTexturedQuad *)*cursor)->vertex[2].texture.halves.uv = tex->uv2;
            ((GouraudTexturedQuad *)*cursor)->vertex[3].texture.halves.uv = tex->uv3;
            gte_stopz(area);
            if (!(*(const u8 *)&primitives->vertices[0].pad) && area <= 0)
                continue;
            if (depth <= 0)
                continue;
            gte_ldv0(primitives->vertices + 3);
            ((GouraudTexturedQuad *)*cursor)->vertex[0].command.word = primitives->colors[0].word;
            ((GouraudTexturedQuad *)*cursor)->vertex[1].command.word = primitives->colors[1].word;
            gte_rtpt();
            depth >>= 2;
            if (depth >= orderingTableBucketCount)
                depth = orderingTableBucketCount - 1;
            gte_stsxy0(&((GouraudTexturedQuad *)*cursor)->vertex[3].screen);
            *(u32 *)(*cursor + FIELD_OFFSET(GouraudTexturedQuad, vertex[2].command)) = primitives->colors[2].word;
            *(u32 *)(*cursor + FIELD_OFFSET(GouraudTexturedQuad, vertex[3].command)) = primitives->colors[3].word;
            {
                u32 *ot = (u32 *)((depth << 2) + (u32)table);
                *(u32 *)*cursor = (*ot & 0xFFFFFF) | (12 << 24);
                *ot = (u32)*cursor & 0xFFFFFF;
            }
            *cursor += 52;
        }
    }
}
