#include "gte_vector.h"
#include "psyq_matrix.h"
#include "level_preview.h"
#include "gouraud_packet.h"

extern void OuterProduct12(void *m, void *in, void *out);
extern s32 RotNclip4(TransformAxis *, TransformAxis *, TransformAxis *, TransformAxis *,
                         u32 *, u32 *, u32 *, u32 *, s32 *, s32 *, s32 *);
extern s32 RotNclip3(TransformAxis *, TransformAxis *, TransformAxis *,
                         u32 *, u32 *, u32 *, s32 *, s32 *, s32 *);
extern void NormalColorCol(TransformAxis *normal, void *color, u32 *result);

#define ZERO_VEC(dest) { \
    __typeof__(dest) out = (dest); \
    out->x = 0; \
    out->y = 0; \
    out->z = 0; \
}

#define ADD_VEC(dest, a, b) { \
    __typeof__(a) first = (a); \
    __typeof__(b) second = (b); \
    __typeof__(dest) out = (dest); \
    s32 x = first->x; \
    s32 y = first->y; \
    s32 z = first->z; \
    s32 dx = second->x; \
    s32 dy = second->y; \
    s32 dz = second->z; \
    x = (u32)x + dx; \
    y = (u32)y + dy; \
    z = (u32)z + dz; \
    out->x = x; \
    out->y = y; \
    out->z = z; \
}

s32 drawLevelPreviewMesh(PreviewLevel *level, PreviewFace *faceBase, TransformAxis *vertexBase,
                  u32 *orderingTable, u8 **cursor, u8 *end) {
    TransformAxis cornerNormal;
    TransformVector average;
    TransformVector firstEdge;
    TransformVector secondEdge;
    TransformVector cross;
    s32 projection, flags, depth;
    TransformAxis *vertices;
    PreviewFace *faces, *face;
    s32 faceIndex, faceLimit;
    s32 packetBytes, cornerCount;
    s32 vertex;
    TransformAxis *faceNormals;
    u8 *color;
    u32 *shaded;
    GouraudPacket *packet;
    GouraudPacket *polygon;
    u32 tag;
    s32 corner, j, contributors;

    faceNormals = __builtin_alloca(level->faceCount * sizeof(*faceNormals));
    faces = (PreviewFace *)((u8 *)faceBase + level->faceOffset);
    vertices = vertexBase + level->firstVertex;

    for (faceIndex = 0; faceIndex < level->faceCount; ++faceIndex) {
        face = &faces[faceIndex];
        POSITION_DELTA(&firstEdge, &vertices[face->indices[0]], &vertices[face->indices[1]]);
        POSITION_DELTA(&secondEdge, &vertices[face->indices[2]], &vertices[face->indices[1]]);
        gteNormalizeVec32To32(&firstEdge.x, &firstEdge.x);
        gteNormalizeVec32To32(&secondEdge.x, &secondEdge.x);
        OuterProduct12(&secondEdge, &firstEdge, &cross);
        gteNormalizeVec32To16(&cross.x, &faceNormals[faceIndex].x);
    }

    packet = (GouraudPacket *)*cursor;
    {
        u32 avail = (u32)(end - (u8 *)packet) / sizeof(GouraudQuad);
        s32 difference = level->faceCount - avail;
        faceLimit = (difference & (difference >> 31)) + avail;
    }

    for (faceIndex = 0; faceIndex < faceLimit; ++faceIndex) {
        s32 visible;

        face = &faces[faceIndex];

        polygon = packet;
        if (face->kind == GOURAUD_QUAD_COMMAND) {
            if (face->doubleSided)
                visible = RotTransPers4(&vertices[face->indices[0]], &vertices[face->indices[1]],
                                        &vertices[face->indices[2]], &vertices[face->indices[3]],
                                        (s32 *)&packet->vertex[0].screen.word, (s32 *)&packet->vertex[1].screen.word, (s32 *)&packet->vertex[2].screen.word, (s32 *)&packet->vertex[3].screen.word, &projection, &flags);
            else
                visible = RotNclip4(&vertices[face->indices[0]], &vertices[face->indices[1]],
                                        &vertices[face->indices[2]], &vertices[face->indices[3]],
                                        &packet->vertex[0].screen.word, &packet->vertex[1].screen.word, &packet->vertex[2].screen.word, &packet->vertex[3].screen.word, &projection, &depth, &flags);
            if (visible <= 0)
                continue;
            packetBytes = sizeof(GouraudQuad);
            cornerCount = 4;
        } else {
            if (face->doubleSided)
                visible = RotTransPers3(&vertices[face->indices[0]], &vertices[face->indices[1]],
                                        &vertices[face->indices[2]], (s32 *)&packet->vertex[0].screen.word, (s32 *)&packet->vertex[1].screen.word,
                                        (s32 *)&packet->vertex[2].screen.word, &projection, &flags);
            else
                visible = RotNclip3(&vertices[face->indices[0]], &vertices[face->indices[1]],
                                        &vertices[face->indices[2]], &packet->vertex[0].screen.word, &packet->vertex[1].screen.word,
                                        &packet->vertex[2].screen.word, &projection, &depth, &flags);
            if (visible <= 0)
                continue;
            packetBytes = sizeof(GouraudTriangle);
            cornerCount = 3;
        }

        PushMatrix();
        for (corner = 0; corner < cornerCount; ++corner) {
            switch (corner) {
            case 0:
                vertex = face->indices[0];
                color = &face->red;
                shaded = &polygon->vertex[0].color;
                break;
            case 1:
                vertex = face->indices[1];
                color = face->color1;
                shaded = &polygon->vertex[1].color;
                break;
            case 2:
                vertex = face->indices[2];
                color = face->color2;
                shaded = &polygon->vertex[2].color;
                break;
            case 3:
                vertex = face->indices[3];
                color = face->color3;
                shaded = &polygon->vertex[3].color;
                break;
            }
            ZERO_VEC(&average);
            contributors = 0;
            for (j = 0; j < level->faceCount; ++j) {
                PreviewFace *neighbor = &faces[j];
                TransformAxis *normal = &faceNormals[j];
                if (neighbor->indices[0] != vertex && neighbor->indices[1] != vertex &&
                    neighbor->indices[2] != vertex &&
                    (neighbor->kind != GOURAUD_QUAD_COMMAND || neighbor->indices[3] != vertex))
                    continue;
                if (gteDotVec16Q12(&faceNormals[faceIndex].x, &normal->x) >= 0x424) {
                    ++contributors;
                    ADD_VEC(&average, &average, normal);
                }
            }
            average.x /= contributors;
            average.y /= contributors;
            average.z /= contributors;
            gteNormalizeVec32To16(&average.x, &cornerNormal.x);
            NormalColorCol(&cornerNormal, color, shaded);
        }
        PopMatrix();
        tag = *orderingTable;
        tag &= 0xFFFFFF;
        tag |= (packetBytes / 4 - 1) << 24;
        packet->tag = tag;
        *orderingTable = (u32)packet & 0xFFFFFF;
        packet = (GouraudPacket *)((u8 *)packet + packetBytes);
    }
    *cursor = (u8 *)packet;
}
