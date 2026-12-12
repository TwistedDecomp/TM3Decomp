#include "projection_scratchpad.h"
#include "gouraud_packet.h"
#include "terrain_geometry.h"
#include "gte_macros.h"

void drawTerrainGouraudModel(const TerrainModel *model, const TerrainPolygon *polygons,
                   const MapVertex *vertices, GpuTag *head, u8 **cursor, u8 *limit) {
    s32 *screen = MODEL_SCREEN_XY;
    s32 *out = MODEL_SCREEN_XY - RTPT_VERTEX_COUNT;
    GouraudPacket *packet = (GouraudPacket *)*cursor;
    u32 capacity = ((u32)limit - (u32)packet) / sizeof(GouraudQuad);
    const TerrainPolygon *face = (const TerrainPolygon *)((const u8 *)polygons + model->polygonByteOffset);
    const MapVertex *vertex = vertices + model->firstVertex;
    s32 i;
    s32 count;

    {
        s32 d = model->polygonCount - (s32)capacity;
        count = (d & (d >> 31)) + capacity;
    }
    i = model->vertexCount;
    while (i > 0) {
        gte_ldv3_contiguous(vertex);
        out += RTPT_VERTEX_COUNT;
        gte_rtpt();
        i -= RTPT_VERTEX_COUNT;
        vertex += RTPT_VERTEX_COUNT;
        gte_stsxy3_contiguous(out);
    }
    for (i = 0; i < count; i++) {
        s32 v0 = face->polygon.vertex[0];
        s32 v1 = face->polygon.vertex[1];
        s32 v2 = face->polygon.vertex[2];
        u8 code = face->polygon.code;
        u8 doubleSided = face->shading.flags.doubleSided;
        s32 firstArea;
        u32 words;
        u32 bytes;

        gte_ldsxy3_p_grouped(&screen[v0], &screen[v1], &screen[v2]);
        if (code == GOURAUD_QUAD_COMMAND) {
            s32 v3;
            s32 secondArea;

            packet->vertex[0].screen.word = screen[v0];
            gte_nclip();
            packet->vertex[1].screen.word = screen[v1];
            packet->vertex[2].screen.word = screen[v2];
            gte_stopz(firstArea);
            v3 = face->polygon.vertex[3];
            gte_ldsxy0_p(&screen[v3]);
            gte_nclip();
            gte_stopz(secondArea);
            if (!doubleSided && secondArea > 0 && firstArea <= 0) {
                face++;
                continue;
            }
            packet->vertex[3].screen.word = screen[v3];
            packet->vertex[0].color = *(const u32 *)face;
            packet->vertex[1].color = face->shading.colors[0];
            packet->vertex[2].color = face->shading.colors[1];
            packet->vertex[3].color = face->shading.colors[2];
            words = sizeof(GouraudQuad) / sizeof(u32) - 1;
            bytes = sizeof(GouraudQuad);
        } else if (code == GOURAUD_TRIANGLE_COMMAND) {
            gte_nclip();
            gte_stopz(firstArea);
            if (!doubleSided && firstArea <= 0) {
                face++;
                continue;
            }
            packet->vertex[0].screen.word = screen[v0];
            packet->vertex[1].screen.word = screen[v1];
            packet->vertex[2].screen.word = screen[v2];
            packet->vertex[0].color = *(const u32 *)face;
            packet->vertex[1].color = face->shading.colors[0];
            packet->vertex[2].color = face->shading.colors[1];
            words = sizeof(GouraudTriangle) / sizeof(u32) - 1;
            bytes = sizeof(GouraudTriangle);
        }
        face++;
        packet->tag = (*(u32 *)head & 0xFFFFFF) | (words << 24);
        *(u32 *)head = (u32)packet & 0xFFFFFF;
        packet = (GouraudPacket *)((u8 *)packet + bytes);
    }
    *cursor = (u8 *)packet;
}
