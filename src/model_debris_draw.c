#include "psyq_matrix.h"
#include "model_debris.h"
#include "ordering_table.h"
#include "textured_quad.h"
#include "gte_macros.h"

extern Matrix debrisPartTransform;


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

#define loadGteMatrix(m) gte_SetRotTransMatrix(m)

void drawModelDebris(ModelDebris *debris, u32 *orderingTable, u8 **cursor, u8 *limit, Matrix *view) {
    Matrix transform;
    ModelGeometryRange *geo;
    s32 depth;
    s32 *screen;
    s32 *out;
    s32 i;
    ModelVertex *vertex;
    ModelFace *face;
    u32 color;

    geo = &debris->part->geometry[DAMAGED_GEOMETRY];
    if ((u32)*cursor + geo->faceCount * sizeof(TexturedQuad) >= (u32)limit)
        return;

    PushMatrix();
    color = 0x60707F;
    CompMatrix(view, &debris->motion.transform, &transform);
    loadGteMatrix(&transform);

    gte_ldv0(&debris->motion.position);
    gte_rtv0tr();
    gte_stsz0(depth);
    if (depth > 0) {
        depth >>= 2;
        if (depth >= orderingTableBucketCount)
            depth = orderingTableBucketCount - 1;
        orderingTable += depth;

        if (!debris->part->usePartPosition) {
            debrisPartTransform.t[0] = -debris->part->position.x;
            debrisPartTransform.t[1] = -debris->part->position.y;
            debrisPartTransform.t[2] = -debris->part->position.z;
            CompMatrix(&transform, &debrisPartTransform, &transform);
        }

        loadGteMatrix(&transform);
        out = (s32 *)0x1F800000;
        screen = (s32 *)0x1F800000;
        i = geo->vertexCount;
        vertex = debris->vertices + geo->firstVertex;
        while (i > 0) {
            gte_ldv3_contiguous(vertex);
            gte_rtpt();
            gte_stsxy3_contiguous(out);
            i -= 3;
            vertex += 3;
            out += 3;
        }

        face = debris->faces + geo->firstFace;
        i = geo->faceCount;
        while (i > 0) {
            switch (face->command & 0x7F) {
            case 0x24: {
                TexturedQuad *packet = (TexturedQuad *)*cursor;
                setPolyXY3(packet, screen[face->vertices[0]], screen[face->vertices[1]],
                           screen[face->vertices[2]]);
                {
                    u32 uv0 = face->uv0Clut;
                    u32 uv1 = face->uv1Page;
                    s32 uv2 = face->uv2;

                    packet->command.color = color | 0x24000000;
                    packet->vertex[0].texture.word = uv0;
                    packet->vertex[1].texture.word = uv1;
                    packet->vertex[2].texture.halves.uv = uv2;
                }
                *cursor += 32;
                *(u32 *)packet = (*orderingTable & 0xFFFFFF) | (7 << 24);
                *orderingTable = (u32)packet & 0xFFFFFF;
                break;
            }
            case 0x2C: {
                TexturedQuad *packet = (TexturedQuad *)*cursor;
                setPolyXY4(packet, screen[face->vertices[0]], screen[face->vertices[1]],
                           screen[face->vertices[2]], screen[face->vertices[3]]);
                {
                    u32 uv0 = face->uv0Clut;
                    u32 uv1 = face->uv1Page;
                    s32 uv2 = face->uv2;
                    s32 uv3 = face->uv3;

                    packet->command.color = color | 0x2C000000;
                    packet->vertex[0].texture.word = uv0;
                    packet->vertex[1].texture.word = uv1;
                    packet->vertex[2].texture.halves.uv = uv2;
                    packet->vertex[3].texture.halves.uv = uv3;
                }
                *cursor += 40;
                *(u32 *)packet = (*orderingTable & 0xFFFFFF) | (9 << 24);
                *orderingTable = (u32)packet & 0xFFFFFF;
                break;
            }
            }
            i--;
            face++;
        }
    }

    PopMatrix();
}
