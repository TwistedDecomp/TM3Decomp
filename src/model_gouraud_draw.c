#include "projection_scratchpad.h"
#include "gouraud_packet.h"
#include "terrain_geometry.h"
#include "gte_macros.h"

s32 drawGouraudModel(TerrainModel *model, TerrainPolygon *polygons, MapVertex *vertices,
                  u32 *entry, u8 **cursor, u8 *limit) {
    s32 *screen;
    s32 *out;
    TerrainPolygon *face;
    const MapVertex *vertex;
    s32 i;

    if ((u32)*cursor + model->polygonCount * 52 >= (u32)limit)
        return 0;
    out = MODEL_SCREEN_XY - RTPT_VERTEX_COUNT;
    screen = MODEL_SCREEN_XY;
    i = model->vertexCount;
    face = (TerrainPolygon *)((u8 *)polygons + model->polygonByteOffset);
    vertex = vertices + model->firstVertex;
    while (i > 0) {
        gte_ldv3_contiguous(vertex);
        out += RTPT_VERTEX_COUNT;
        gte_rtpt();
        i -= RTPT_VERTEX_COUNT;
        vertex += RTPT_VERTEX_COUNT;
        gte_stsxy3_contiguous(out);
    }
    for (i = 0; i < model->polygonCount; i++) {
        s32 v0 = face->polygon.vertex[0];
        s32 v1 = face->polygon.vertex[1];
        s32 v2 = face->polygon.vertex[2];
        u8 code = face->polygon.code;
        u8 doubleSided = face->shading.flags.doubleSided;
        s32 area;
        u32 words;
        u32 size;

        gte_ldsxy3_p_grouped(&screen[v0], &screen[v1], &screen[v2]);
        if (code == GOURAUD_QUAD_COMMAND) {
            s32 v3;
            s32 *p3;

            ((GouraudPacket *)*cursor)->vertex[0].screen.word = screen[v0];
            gte_nclip();
            gte_stopz(area);
            v3 = face->polygon.vertex[3];
            if (!doubleSided && area <= 0) {
                face++;
                continue;
            }
            p3 = &screen[v3];
            gte_ldsxy0_p(p3);
            ((GouraudPacket *)*cursor)->vertex[1].screen.word = screen[v1];
            ((GouraudPacket *)*cursor)->vertex[2].screen.word = screen[v2];
            ((GouraudPacket *)*cursor)->vertex[3].screen.word = *p3;
            ((GouraudPacket *)*cursor)->vertex[0].color = *(u32 *)face;
            ((GouraudPacket *)*cursor)->vertex[1].color = face->shading.colors[0];
            ((GouraudPacket *)*cursor)->vertex[2].color = face->shading.colors[1];
            ((GouraudPacket *)*cursor)->vertex[3].color = face->shading.colors[2];
            size = sizeof(GouraudQuad);
            words = sizeof(GouraudQuad) / sizeof(u32) - 1;
        } else if (code == GOURAUD_TRIANGLE_COMMAND) {
            gte_nclip();
            gte_stopz(area);
            ((GouraudPacket *)*cursor)->vertex[0].screen.word = screen[v0];
            if (!doubleSided && area <= 0) {
                face++;
                continue;
            }
            ((GouraudPacket *)*cursor)->vertex[1].screen.word = screen[v1];
            ((GouraudPacket *)*cursor)->vertex[2].screen.word = screen[v2];
            ((GouraudPacket *)*cursor)->vertex[0].color = *(u32 *)face;
            ((GouraudPacket *)*cursor)->vertex[1].color = face->shading.colors[0];
            ((GouraudPacket *)*cursor)->vertex[2].color = face->shading.colors[1];
            words = sizeof(GouraudTriangle) / sizeof(u32) - 1;
            size = sizeof(GouraudTriangle);
        } else {
            return 0;
        }
        ((GouraudPacket *)*cursor)->tag = (*entry & 0xFFFFFF) | (words << 24);
        *entry = (u32)*cursor & 0xFFFFFF;
        *cursor += size;
        face++;
    }
    return 1;
}
