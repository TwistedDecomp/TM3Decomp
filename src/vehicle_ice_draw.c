#include "battle_state.h"
#include "projection_scratchpad.h"
#include "vehicle_render.h"
#include "psyq_matrix.h"
#include "textured_quad.h"
#include "gpu_draw_mode.h"
#include "gte_macros.h"
#include "effect_matrix.h"

typedef struct {
    s32 x, y, z;
} WheelTranslation;

typedef struct {
    s16 m[3][3];
    s16 pad;
    WheelTranslation t;
} WheelMatrix;

typedef struct {
    GpuTag tag;
    struct { u8 r, g, b, code; s32 screen; } vertex[4];
} VehicleOverlayPacket;


static inline void setWheelTranslation(WheelMatrix *m, ModelPart *part, struct VehicleWheel *wheel) {
    WheelTranslation *t = &m->t;
    s32 x = part->position.x;
    s32 y = part->position.y;
    s32 dy = wheel->suspensionOffset;
    s32 z = part->position.z;

    t->x = x;
    t->y = y + dy;
    t->z = z;
}

void drawVehicleIceShell(u8 *order, u32 *entry, u8 **cursor, u8 *limit,
                   RenderVehicle *vehicle, s32 level) {
    PartList *list = vehicle->base.model.lists[level];
    ModelPart *parts;
    ModelFace *faces;
    ModelVertex *vertices;
    u32 shade;
    Matrix *previous;
    s32 geometry;
    u8 *out = *cursor;
    s32 *screen;
    s32 light;
    u8 count;
    u32 needed;

    needed = list->faceCount * 76 + 8;
    if ((u32)out + needed >= (u32)limit)
        return;

    parts = list->parts;
    light = vehicle->base.renderShade;
    shade = ((u32)light << 16) | ((u32)light << 8) | (u32)light;
    {
        s32 diff = light - 127;
        light = (diff & (diff >> 31)) + 127;
    }
    faces = vehicle->base.model.faces[level];
    vertices = vehicle->base.model.vertices[level];
    if (vehicle->base.invisibilityFrames)
        shade |= 0x02000000;

    screen = VEHICLE_SCREEN_XY;
    previous = 0;
    count = *order;
    geometry = vehicle->base.geometryIndex;
    for (; count != 0; count--) {
        ModelPart *part = &parts[*++order];
        ModelGeometryRange *range = &part->geometry[geometry];
        s32 kind = part->kind;
        struct VehicleWheel *wheel;
        Matrix *matrix;
        s32 *sout;
        ModelVertex *vertex;
        ModelFace *face;
        s32 i;

        if (kind < 0) {
            matrix = (Matrix *)0x1F800080;
        } else {
            switch ((u32)kind) {
            case 0: {
                WheelMatrix *wm = (WheelMatrix *)0x1F800040;
                wheel = &vehicle->base.wheels[0];
                setWheelTranslation(wm, part, wheel);
                setRotationMatrixXY(wheel->spinAngle, wheel->steeringAngle, (Matrix *)wm);
                CompMatrix((Matrix *)0x1F800080, (Matrix *)wm, (Matrix *)wm);
                matrix = (Matrix *)wm;
                break;
            }
            case 1: {
                WheelMatrix *wm = (WheelMatrix *)0x1F800000;
                wheel = &vehicle->base.wheels[1];
                setWheelTranslation(wm, part, wheel);
                setRotationMatrixXY(-wheel->spinAngle, wheel->steeringAngle + 0x800, (Matrix *)wm);
                CompMatrix((Matrix *)0x1F800080, (Matrix *)wm, (Matrix *)wm);
                matrix = (Matrix *)wm;
                break;
            }
            case 2: {
                WheelMatrix *wm = (WheelMatrix *)0x1F800060;
                wheel = &vehicle->base.wheels[3];
                setWheelTranslation(wm, part, wheel);
                setRotationMatrixX(wheel->spinAngle, (Matrix *)wm);
                CompMatrix((Matrix *)0x1F800080, (Matrix *)wm, (Matrix *)wm);
                matrix = (Matrix *)wm;
                break;
            }
            case 3: {
                WheelMatrix *wm = (WheelMatrix *)0x1F800020;
                wheel = &vehicle->base.wheels[2];
                setWheelTranslation(wm, part, wheel);
                setRotationMatrixXY(-wheel->spinAngle, 0x800, (Matrix *)wm);
                CompMatrix((Matrix *)0x1F800080, (Matrix *)wm, (Matrix *)wm);
                matrix = (Matrix *)wm;
                break;
            }
            default:
                if (!vehicle->base.partMatrix) {
                    matrix = (Matrix *)0x1F800080;
                } else {
                    matrix = vehicle->base.partMatrix(vehicle, kind, part);
                    if (!matrix)
                        continue;
                }
                break;
            }
        }

        if (matrix != previous) {
            gte_SetRotTransMatrix(matrix);
            previous = matrix;
        }

        sout = screen - RTPT_VERTEX_COUNT;
        vertex = vertices + range->firstVertex;
        i = range->vertexCount;
        while (i > 0) {
            gte_ldv3_contiguous(vertex);
            sout += RTPT_VERTEX_COUNT;
            gte_rtpt();
            i -= RTPT_VERTEX_COUNT;
            vertex += RTPT_VERTEX_COUNT;
            gte_stsxy3_contiguous(sout);
        }

        face = faces + range->firstFace;
        i = range->faceCount;
        while (i > 0) {
            u8 cmd = face->command;
            u8 code = cmd & 0x7F;
            s32 area;

            switch (code) {
            case 0x24: {
                TexturedQuad *packet;
                VehicleOverlayPacket *overlay;
                s32 a, b, c;

                if (!(cmd & 0x80)) {
                    u8 v0 = face->vertices[0], v1 = face->vertices[1], v2 = face->vertices[2];
                    gte_ldsxy3_p_grouped(&screen[v0], &screen[v1], &screen[v2]);
                    gte_nclip();
                    gte_stopz(area);
                    if (area <= 0)
                        break;
                }
                packet = (TexturedQuad *)out;
                {
                    u8 v0 = face->vertices[0], v1 = face->vertices[1], v2 = face->vertices[2];
                    a = screen[v0];
                    b = screen[v1];
                    c = screen[v2];
                }
                packet->vertex[0].screen = a;
                packet->vertex[1].screen = b;
                packet->vertex[2].screen = c;
                {
                    u32 uv0 = face->uv0Clut;
                    u32 uv1 = face->uv1Page;
                    s32 uv2 = face->uv2;

                    packet->command.color = shade | 0x24000000;
                    packet->vertex[0].texture.word = uv0;
                    packet->vertex[1].texture.word = uv1;
                    packet->vertex[2].texture.halves.uv = uv2;
                }
                out += 32;
                overlay = (VehicleOverlayPacket *)out;
                overlay->tag.length = 6;
                overlay->vertex[0].code = 0x32;
                overlay->vertex[0].screen = a;
                overlay->vertex[1].screen = b;
                overlay->vertex[2].screen = c;
                overlay->vertex[0].r = light * 2;
                overlay->vertex[0].g = light * 2;
                overlay->vertex[0].b = light * 2;
                overlay->vertex[1].r = 0;
                overlay->vertex[1].g = light * 2;
                overlay->vertex[1].b = light * 2;
                overlay->vertex[2].r = 0;
                overlay->vertex[2].g = 0;
                overlay->vertex[2].b = light * 2;
                gpuLinkPacket((GpuTag *)entry, &overlay->tag);
                out += 28;
                {
                    u32 tag = *entry & 0xFFFFFF;
                    tag |= 7 << 24;
                    *(u32 *)packet = tag;
                }
                *entry = (u32)packet & 0xFFFFFF;
                break;
            }
            case 0x2C: {
                TexturedQuad *packet;
                VehicleOverlayPacket *overlay;
                s32 a, b, c, d;

                if (!(cmd & 0x80)) {
                    u8 v0 = face->vertices[0], v1 = face->vertices[1], v2 = face->vertices[2];
                    gte_ldsxy3_p_grouped(&screen[v0], &screen[v1], &screen[v2]);
                    gte_nclip();
                    gte_stopz(area);
                    if (area <= 0) {
                        u8 v3 = face->vertices[3];
                        gte_ldsxy0_p(&screen[v3]);
                        gte_nclip();
                        gte_stopz(area);
                        if (area > 0)
                            break;
                    }
                }
                packet = (TexturedQuad *)out;
                {
                    u8 v0 = face->vertices[0], v1 = face->vertices[1], v2 = face->vertices[2], v3 = face->vertices[3];
                    a = screen[v0];
                    b = screen[v1];
                    c = screen[v2];
                    d = screen[v3];
                }
                packet->vertex[0].screen = a;
                packet->vertex[1].screen = b;
                packet->vertex[2].screen = c;
                packet->vertex[3].screen = d;
                {
                    u32 uv0 = face->uv0Clut;
                    u32 uv1 = face->uv1Page;
                    s32 uv2 = face->uv2;
                    s32 uv3 = face->uv3;

                    packet->command.color = shade | ((u32)code << 24);
                    packet->vertex[0].texture.word = uv0;
                    packet->vertex[1].texture.word = uv1;
                    packet->vertex[2].texture.halves.uv = uv2;
                    packet->vertex[3].texture.halves.uv = uv3;
                }
                out += 40;
                overlay = (VehicleOverlayPacket *)out;
                overlay->tag.length = 8;
                overlay->vertex[0].code = 0x3A;
                overlay->vertex[0].screen = a;
                overlay->vertex[1].screen = b;
                overlay->vertex[2].screen = c;
                overlay->vertex[3].screen = d;
                overlay->vertex[0].r = 0;
                overlay->vertex[0].g = light * 2;
                overlay->vertex[0].b = light * 2;
                overlay->vertex[1].r = 0;
                overlay->vertex[1].g = 0;
                overlay->vertex[1].b = light * 2;
                overlay->vertex[2].r = 0;
                overlay->vertex[2].g = light * 2;
                overlay->vertex[2].b = light * 2;
                overlay->vertex[3].r = light * 2;
                overlay->vertex[3].g = light * 2;
                overlay->vertex[3].b = light * 2;
                gpuLinkPacket((GpuTag *)entry, &overlay->tag);
                out += 36;
                {
                    u32 tag = *entry & 0xFFFFFF;
                    tag |= 9 << 24;
                    *(u32 *)packet = tag;
                }
                *entry = (u32)packet & 0xFFFFFF;
                break;
            }
            }
            face++;
            i--;
        }
    }

    setDrawTPage((DrawModePacket *)out, 0, gBattleState.options.drawDither, 0x20);
    out += 8;
    *cursor = out;
}
