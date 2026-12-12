#include "battle_state.h"
#include "projection_scratchpad.h"
#include "vehicle_render.h"
#include "psyq_matrix.h"
#include "textured_quad.h"
#include "gpu_draw_mode.h"
#include "gte_macros.h"
#include "effect_matrix.h"

typedef struct { s32 x, y, z; } Vec3;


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

void drawVehicleParts(u8 *order, u32 *entry, u8 **cursor, u8 *limit,
                   RenderVehicle *vehicle, s32 level) {
    PartList *list = vehicle->base.model.lists[level];
    u8 *out = *cursor;
    ModelPart *parts;
    ModelFace *faces;
    ModelVertex *vertices;
    u32 shade;
    Matrix *previous;
    s32 translucent;
    s32 geometry;
    s32 *screen;
    u8 count;

    if ((u32)(out + (list->faceCount * sizeof(TexturedQuad) + sizeof(DrawModePacket))) >= (u32)limit)
        return;

    parts = list->parts;
    {
        u32 s = vehicle->base.renderShade;
        shade = (s << 16) | (s << 8) | s;
    }
    faces = vehicle->base.model.faces[level];
    translucent = vehicle->base.invisibilityFrames;
    vertices = vehicle->base.model.vertices[level];
    if (translucent)
        shade |= 0x02000000;

    screen = VEHICLE_SCREEN_XY;
    previous = 0;
    count = *order;
    geometry = vehicle->base.geometryIndex;
    while (count != 0) {
        ModelPart *part = &parts[*++order];
        ModelGeometryRange *range = &part->geometry[geometry];
        struct VehicleWheel *wheel;
        Matrix *matrix;
        s32 kind = part->kind;
        u32 commandMask = 0x7F;
        s32 *outScreen;
        ModelVertex *vertex;
        ModelFace *face;
        s32 i;

        if (kind < 0) {
            matrix = (Matrix *)0x1F800080;
        } else {
            switch ((u32)kind) {
            case 0: {
                Matrix *m = (Matrix *)0x1F800040;
                Vec3 *t;
                s32 x, y, z;
                wheel = &vehicle->base.wheels[0];
                t = (Vec3 *)0x1F800054;
                x = part->position.x;
                y = part->position.y + wheel->suspensionOffset;
                z = part->position.z;
                t->x = x;
                t->y = y;
                t->z = z;
                setRotationMatrixXY(wheel->spinAngle, wheel->steeringAngle, m);
                CompMatrix((Matrix *)0x1F800080, m, m);
                matrix = m;
                break;
            }
            case 1: {
                Matrix *m = (Matrix *)0x1F800000;
                Vec3 *t;
                s32 x, y, z;
                wheel = &vehicle->base.wheels[1];
                t = (Vec3 *)0x1F800014;
                x = part->position.x;
                y = part->position.y + wheel->suspensionOffset;
                z = part->position.z;
                t->x = x;
                t->y = y;
                t->z = z;
                setRotationMatrixXY(-wheel->spinAngle, wheel->steeringAngle + 0x800, m);
                CompMatrix((Matrix *)0x1F800080, m, m);
                matrix = m;
                break;
            }
            case 2: {
                Matrix *m = (Matrix *)0x1F800060;
                Vec3 *t;
                s32 x, y, z;
                wheel = &vehicle->base.wheels[3];
                t = (Vec3 *)0x1F800074;
                x = part->position.x;
                y = part->position.y + wheel->suspensionOffset;
                z = part->position.z;
                t->x = x;
                t->y = y;
                t->z = z;
                setRotationMatrixX(wheel->spinAngle, m);
                CompMatrix((Matrix *)0x1F800080, m, m);
                matrix = m;
                break;
            }
            case 3: {
                Matrix *m = (Matrix *)0x1F800020;
                Vec3 *t;
                s32 x, y, z;
                wheel = &vehicle->base.wheels[2];
                t = (Vec3 *)0x1F800034;
                x = part->position.x;
                y = part->position.y + wheel->suspensionOffset;
                z = part->position.z;
                t->x = x;
                t->y = y;
                t->z = z;
                setRotationMatrixXY(-wheel->spinAngle, 0x800, m);
                CompMatrix((Matrix *)0x1F800080, m, m);
                matrix = m;
                break;
            }
            default:
                if (!vehicle->base.partMatrix) {
                    matrix = (Matrix *)0x1F800080;
                    break;
                }
                matrix = vehicle->base.partMatrix(vehicle, kind, part);
                if (!matrix)
                    goto next_part;
                break;
            }
        }

        if (matrix != previous) {
            gte_SetRotTransMatrix(matrix);
            previous = matrix;
        }

        outScreen = screen - RTPT_VERTEX_COUNT;
        vertex = vertices + range->firstVertex;
        i = range->vertexCount;
        while (i > 0) {
            gte_ldv3_contiguous(vertex);
            outScreen += RTPT_VERTEX_COUNT;
            gte_rtpt();
            i -= RTPT_VERTEX_COUNT;
            vertex += RTPT_VERTEX_COUNT;
            gte_stsxy3_contiguous(outScreen);
        }

        face = faces + range->firstFace;
        i = range->faceCount;
        while (i > 0) {
            u8 cmd = face->command;
            u8 code = cmd & commandMask;
            s32 area;

            switch (code) {
            case 0x24: {
                u32 paddr;
                if (!(cmd & 0x80)) {
                    gte_ldsxy3_p_grouped(&screen[face->vertices[0]], &screen[face->vertices[1]],
                                         &screen[face->vertices[2]]);
                    gte_nclip();
                    gte_stopz(area);
                    if (area <= 0)
                        break;
                }
                paddr = (u32)out;
                setPolyXY3((TexturedQuad *)out, screen[face->vertices[0]], screen[face->vertices[1]],
                           screen[face->vertices[2]]);
                {
                    u32 uv0 = face->uv0Clut;
                    u32 uv1 = face->uv1Page;
                    s32 uv2 = face->uv2;

                    ((TexturedQuad *)out)->command.color = shade | 0x24000000;
                    ((TexturedQuad *)out)->vertex[0].texture.word = uv0;
                    ((TexturedQuad *)out)->vertex[1].texture.word = uv1;
                    ((TexturedQuad *)out)->vertex[2].texture.halves.uv = uv2;
                }
                out += sizeof(TexturedTriangle);
                paddr &= 0xFFFFFF;
                *(u32 *)(out - sizeof(TexturedTriangle)) = (*entry & 0xFFFFFF) | (7 << 24);
                *entry = paddr;
                break;
            }
            case 0x2C: {
                u32 paddr;
                if (!(cmd & 0x80)) {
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
                paddr = (u32)out;
                setPolyXY4((TexturedQuad *)out, screen[face->vertices[0]], screen[face->vertices[1]],
                           screen[face->vertices[2]], screen[face->vertices[3]]);
                {
                    u32 uv0 = face->uv0Clut;
                    u32 uv1 = face->uv1Page;
                    s32 uv2 = face->uv2;
                    s32 uv3 = face->uv3;

                    ((TexturedQuad *)out)->command.color = shade | ((u32)code << 24);
                    ((TexturedQuad *)out)->vertex[0].texture.word = uv0;
                    ((TexturedQuad *)out)->vertex[1].texture.word = uv1;
                    ((TexturedQuad *)out)->vertex[2].texture.halves.uv = uv2;
                    ((TexturedQuad *)out)->vertex[3].texture.halves.uv = uv3;
                }
                out += sizeof(TexturedQuad);
                paddr &= 0xFFFFFF;
                *(u32 *)(out - sizeof(TexturedQuad)) = (*entry & 0xFFFFFF) | (9 << 24);
                *entry = paddr;
                break;
            }
            }
            face++;
            i--;
        }
    next_part:
        count--;
    }

    if (translucent) {
        DrawModePacket *mode = (DrawModePacket *)out;
        setDrawTPage(mode, 0, gBattleState.options.drawDither, 0x60);
        out += sizeof(DrawModePacket);
    }
    *cursor = out;
}
