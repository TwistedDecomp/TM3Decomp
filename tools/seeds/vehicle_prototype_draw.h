#ifndef TM3_VEHICLE_PROTOTYPE_DRAW_H
#define TM3_VEHICLE_PROTOTYPE_DRAW_H

#include <vehicle_render.h>
#include "textured_quad.h"
#include "gte_macros.h"

/* These prototypes read the scratchpad with LW even at halfword-aligned
 * addresses. Keep word accesses at the original addresses for the R3000.
 * The nine rotation halfwords have no padding before translation. */
static inline void loadPrototypeMatrix(const u8 *base) {
    const u32 *rotation = (const u32 *)base;
    const u32 *translation = (const u32 *)(base + 18);

    gte_ldRot0123(rotation[0], rotation[1], rotation[2], rotation[3]);
    gte_ldRot33Trans(rotation[4], translation[0], translation[1], translation[2]);
}

/* The three leaves have the same part and packet loop. The packed RGB and
 * translucency bit computed in retail are overwritten by the part kind.
 * Only the scalar shade reaches the packet command. */
static inline void drawPrototypeGeometry(s8 *order, u32 *entry, u8 **cursor,
                                         RenderVehicle *vehicle, s32 level, u32 shade) {
    PartList *list = vehicle->base.model.lists[level];
    ModelFace *faces = vehicle->base.model.faces[level];
    ModelVertex *vertices = vehicle->base.model.vertices[level];
    ModelPart *parts = list->parts;
    s32 geometry = vehicle->base.geometryIndex;
    const u8 *previous = 0;
    u8 *out = *cursor;
    s32 partCount = *order;

    if (partCount <= 0) {
        goto done;
    }

    do {
        ModelPart *part = &parts[*++order];
        s32 kind = part->kind;
        const u8 *matrix;
        ModelGeometryRange *range;
        s32 *screen;
        s32 *outScreen;
        ModelVertex *vertex;
        ModelFace *face;
        s32 count;

        /* The four nonnegative cases all fall through to the final scratchpad slot. */
        matrix = (const u8 *)(kind < 0 ? 0x1F800078 : 0x1F800096);
        if (matrix != previous) {
            previous = matrix;
            loadPrototypeMatrix(matrix);
        }

        range = &part->geometry[geometry];
        screen = (s32 *)0x1F8000D2;
        vertex = vertices + (u16)range->firstVertex;
        count = (u16)range->vertexCount;
        if (count == 0) {
            continue;
        }

        outScreen = screen;
        do {
            gte_ldv3_contiguous(vertex);
            count -= 3;
            gte_rtpt();
            vertex += 3;
            gte_stsxy3_contiguous(outScreen);
            outScreen += 3;
        } while (count > 0);

        face = faces + (u16)range->firstFace;
        count = (u16)range->faceCount;
        if (count <= 0) {
            continue;
        }

        do {
            u32 colorCmd = *(const u32 *)face;
            u32 indices = *(const u32 *)face->vertices;
            u32 cmd = colorCmd >> 24;
            u32 code = cmd & 0x7F;
            u32 doubleSided = cmd & 0x80;
            s32 *p0 = &screen[indices & 0xFF];
            s32 *p1 = &screen[(indices >> 8) & 0xFF];
            s32 *p2 = &screen[(indices >> 16) & 0xFF];
            s32 s0, s1, s2;
            s32 packetSize;

            if (!doubleSided) {
                s32 area;
                gte_ldsxy3_p_grouped(p0, p1, p2);
                s0 = *p0;
                s1 = *p1;
                gte_nclip();
                gte_stopz(area);
                s2 = *p2;
                if (area <= 0) {
                    goto next_face;
                }
            } else {
                s0 = *p0;
                s1 = *p1;
                s2 = *p2;
            }

            if (code == 0x24) {
                /* POLY_FT3 (32 B, len 7) */
                TexturedTriangle *pkt = (TexturedTriangle *)out;
                pkt->vertex[0].screen = s0;
                pkt->vertex[1].screen = s1;
                pkt->vertex[2].screen = s2;
                pkt->vertex[0].texture.word = face->uv0Clut;
                pkt->vertex[1].texture.word = face->uv1Page;
                pkt->vertex[2].texture.halves.uv = face->uv2;
                pkt->command.color = (colorCmd & 0x7FFFFFFF) | shade;
                pkt->tag.length = 7;
                packetSize = sizeof(*pkt);
            } else {
                /* POLY_FT4 (40 B, len 9) */
                TexturedQuad *pkt = (TexturedQuad *)out;
                s32 s3 = screen[indices >> 24];
                pkt->vertex[0].screen = s0;
                pkt->vertex[1].screen = s1;
                pkt->vertex[2].screen = s2;
                pkt->vertex[3].screen = s3;
                pkt->vertex[0].texture.word = face->uv0Clut;
                pkt->vertex[1].texture.word = face->uv1Page;
                pkt->vertex[2].texture.halves.uv = face->uv2;
                pkt->vertex[3].texture.halves.uv = face->uv3;
                pkt->command.color = (colorCmd & 0x7FFFFFFF) | shade;
                pkt->tag.length = 9;
                packetSize = sizeof(*pkt);
            }

            /* The prototype clears the high byte of the new ordering-table head. */
            *(u32 *)out = (*(u32 *)out & 0xFF000000) | (*entry & 0x00FFFFFF);
            *entry = (u32)out & 0x00FFFFFF;
            out += packetSize;

        next_face:
            face++;
        } while (--count > 0);
    } while (--partCount > 0);

done:
    *cursor = out;
}

#endif
