#ifndef TM3_BILLBOARD_QUAD_H
#define TM3_BILLBOARD_QUAD_H

#include "psyq_matrix.h"
#include "ordering_table.h"
#include "effect_matrix.h"
#include "textured_quad.h"
#include "identity_rotation.h"

static inline void prepareBillboard(EffectMatrix *matrix, MapVertex *corners, s32 width, s32 height) {
    corners[2].x = (s32)(0u - width) / 2;
    corners[0].x = (s32)(0u - width) / 2;
    corners[3].x = width / 2;
    corners[1].x = width / 2;
    corners[1].y = (s32)(0u - height) / 2;
    corners[0].y = (s32)(0u - height) / 2;
    corners[3].y = height / 2;
    corners[2].y = height / 2;
    corners[3].z = 0;
    corners[2].z = 0;
    corners[1].z = 0;
    corners[0].z = 0;
    SET_IDENTITY_ROTATION(matrix);
    SetRotMatrix(&matrix->transform);
    SetTransMatrix(&matrix->transform);
}

static inline void submitBillboard(u32 *orderingTable, u8 **cursor, u32 color,
                                   const QuadTexture *texture, s32 blend) {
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
        gpuLinkPacket((GpuTag *)orderingTable, (GpuTag *)*cursor);
    } else {
        gpuLinkPacket((GpuTag *)orderingTable, (GpuTag *)*cursor);
    }
    *cursor += sizeof(TexturedQuad);
}

#endif
