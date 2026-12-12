#include "model_parts.h"
#include "textured_quad.h"
#include "gte_macros.h"

static inline void setPolyXY3(TexturedQuad *packet, s32 p0, s32 p1, s32 p2) {
    packet->vertex[0].screen = p0;
    packet->vertex[1].screen = p1;
    packet->vertex[2].screen = p2;
}

static inline void setPolyXY4(TexturedQuad *packet, s32 p0, s32 p1, s32 p2, s32 p3) {
    packet->vertex[0].screen = p0;
    packet->vertex[1].screen = p1;
    packet->vertex[2].screen = p2;
    packet->vertex[3].screen = p3;
}

s32 drawTexturedModelPart(PartModel *owner, s32 partIndex, u32 *entry, u8 **cursor, u8 *limit) {
    ModelPart *parts = owner->lists[0]->parts;
    ModelPart *part = &parts[(s16)partIndex];
    ModelFace *faces = owner->faces[0];
    ModelVertex *vertices = owner->vertices[CAR_DETAIL_HIGH];
    u16 firstFace = part->geometry[MODEL_GEOMETRY].firstFace;
    u16 vertexCount = part->geometry[MODEL_GEOMETRY].vertexCount;
    u16 firstVertex = part->geometry[MODEL_GEOMETRY].firstVertex;
    u16 faceCount = part->geometry[MODEL_GEOMETRY].faceCount;
    s32 *screen;
    s32 *out;
    s32 i;
    ModelVertex *vertex;
    ModelFace *face;

    screen = (s32 *)0x1F800000;
    if ((u32)*cursor + part->geometry[MODEL_GEOMETRY].faceCount * sizeof(TexturedQuad) >= (u32)limit)
        return 0;
    vertex = vertices + (s16)firstVertex;
    out = (s32 *)0x1F800000;
    i = (s16)vertexCount;
    while (i > 0) {
        gte_ldv3_pairs(vertex);
        gte_rtpt();
        gte_stsxy3_contiguous(out);
        i -= 3;
        vertex += 3;
        out += 3;
    }
    i = (s16)faceCount;
    face = faces + (s16)firstFace;
    while (i > 0) {
        s32 area;

        switch (face->command & 0x7F) {
        case 0x24: {
            TexturedQuad *packet;

            if (!(face->command & 0x80)) {
                gte_ldsxy3_p_grouped(&screen[face->vertices[0]], &screen[face->vertices[1]],
                                     &screen[face->vertices[2]]);
                gte_nclip();
                gte_stopz(area);
                if (area <= 0)
                    break;
            }
            packet = (TexturedQuad *)*cursor;
            setPolyXY3(packet, screen[face->vertices[0]], screen[face->vertices[1]],
                       screen[face->vertices[2]]);
            {
                u32 uv0 = face->uv0Clut;
                u32 uv1 = face->uv1Page;
                s32 uv2 = face->uv2;

                packet->vertex[0].texture.word = uv0;
                packet->vertex[1].texture.word = uv1;
                packet->vertex[2].texture.halves.uv = uv2;
            }
            *(u32 *)packet = (*entry & 0xFFFFFF) | (7 << 24);
            *entry = (u32)packet & 0xFFFFFF;
            packet->command.color = ((u32)(face->command & ~0x80) << 24) | 0x808080;
            *cursor += 32;
            break;
        }
        case 0x2C: {
            TexturedQuad *packet;

            if (!(face->command & 0x80)) {
                gte_ldsxy3_p_grouped(&screen[face->vertices[0]], &screen[face->vertices[1]],
                                     &screen[face->vertices[2]]);
                gte_nclip();
                gte_stopz(area);
                if (area <= 0) {
                    gte_ldsxy0_p(&screen[face->vertices[3]]);
                    gte_nclip();
                    gte_stopz(area);
                    if (area > 0)
                        break;
                }
            }
            packet = (TexturedQuad *)*cursor;
            setPolyXY4(packet, screen[face->vertices[0]], screen[face->vertices[1]],
                       screen[face->vertices[2]], screen[face->vertices[3]]);
            {
                u32 uv0 = face->uv0Clut;
                u32 uv1 = face->uv1Page;
                s32 uv2 = face->uv2;
                s32 uv3 = face->uv3;

                packet->vertex[0].texture.word = uv0;
                packet->vertex[1].texture.word = uv1;
                packet->vertex[2].texture.halves.uv = uv2;
                packet->vertex[3].texture.halves.uv = uv3;
            }
            *(u32 *)packet = (*entry & 0xFFFFFF) | (9 << 24);
            *entry = (u32)packet & 0xFFFFFF;
            packet->command.color = ((u32)(face->command & ~0x80) << 24) | 0x808080;
            *cursor += 40;
            break;
        }
        }
        i--;
        face++;
    }
    return 1;
}
