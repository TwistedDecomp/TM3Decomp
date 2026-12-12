#include "billboard_quad.h"

void drawBillboardQuad(void *origin, s32 width, s32 height, u32 color, const QuadTexture *texture,
                   u32 *orderingTable, u8 **cursor, s32 blend, u8 *limit) {
    EffectMatrix matrix;
    MapVertex corners[4];
    s32 flags, cue;
    s32 depth;

    if ((u32)*cursor + 48 >= (u32)limit) {
        return;
    }
    PushMatrix();
    RotTrans(origin, (GteVector *)matrix.transform.t, &flags);
    prepareBillboard(&matrix, corners, width, height);
    depth = RotTransPers4(&corners[0], &corners[1], &corners[2], &corners[3],
                          &((TexturedQuad *)*cursor)->vertex[0].screen, &((TexturedQuad *)*cursor)->vertex[1].screen,
                          &((TexturedQuad *)*cursor)->vertex[2].screen, &((TexturedQuad *)*cursor)->vertex[3].screen,
                          &cue, &flags);
    if (depth >= 9) {
        s32 difference = 96u - depth;
        depth = 0u - (difference & (difference >> 31));
        if (depth >= orderingTableBucketCount) {
            depth = orderingTableBucketCount - 1;
        }
        ((TexturedQuad *)*cursor)->command.color = color;
        ((TexturedQuad *)*cursor)->vertex[0].texture.word = texture->uv0Clut;
        ((TexturedQuad *)*cursor)->vertex[1].texture.word = texture->uv1Page;
        ((TexturedQuad *)*cursor)->vertex[2].texture.halves.uv = texture->uv2;
        ((TexturedQuad *)*cursor)->vertex[3].texture.halves.uv = texture->uv3;
        ((TexturedQuad *)*cursor)->tag.length = 9;
        ((TexturedQuad *)*cursor)->command.bytes.code = 0x2C;
        if (blend) {
            ((TexturedQuad *)*cursor)->vertex[1].texture.halves.page &= 0xFF9F;
            if (blend != 4) {
                ((TexturedQuad *)*cursor)->vertex[1].texture.halves.page |= (u32)blend << 5;
            }
            ((TexturedQuad *)*cursor)->command.bytes.code |= 2;
            gpuLinkPacket((GpuTag *)&orderingTable[depth], (GpuTag *)*cursor);
        } else {
            gpuLinkPacket((GpuTag *)&orderingTable[depth], (GpuTag *)*cursor);
        }
        *cursor += sizeof(TexturedQuad);
    }
    PopMatrix();
}
