#include "psyq_matrix.h"
#include "ordering_table.h"
#include "textured_quad.h"
#include "gpu_tag.h"

void drawTexturedQuad(MapVertex *corners, u32 color, const QuadTexture *texture,
                   u32 *orderingTable, u8 **cursor, s32 blend, u8 *limit, s32 bias) {
    s32 interpolation, flags, depth;

    /* Retail reserves 48 bytes before submitting this 40-byte packet. */
    if ((u32)*cursor + 0x30u >= (u32)limit) {
        return;
    }
    depth = RotTransPers4(&corners[0], &corners[1], &corners[2], &corners[3],
                          &((TexturedQuad *)*cursor)->vertex[0].screen, &((TexturedQuad *)*cursor)->vertex[1].screen,
                          &((TexturedQuad *)*cursor)->vertex[2].screen, &((TexturedQuad *)*cursor)->vertex[3].screen,
                          &interpolation, &flags);
    if (depth < 9) {
        return;
    }
    {
        /* Clamp the biased depth to zero using the signed difference. */
        s32 delta = (u32)bias - depth;
        depth = 0u - (delta & (delta >> 31));
    }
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
