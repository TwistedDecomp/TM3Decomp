#include "psyq_matrix.h"
#include "tile_map.h"
#include "terrain_background.h"
#include "gte_inline_c.h"

BackgroundTexturedQuad *backgroundTexturedQuads;
TerrainBackgroundHeader *backgroundHeader;
BackgroundGouraudQuad *backgroundGouraudQuads;
BackgroundFlatQuad *backgroundFlatQuads;

#define DRAW_BG_QUADS(recordType, packetType, recordsPtr, countExpr, stsxy3Macro, fourthScreen) \
    { \
        u32 _c = (countExpr); \
        recordType *record = (recordsPtr); \
        i = 0; \
        if (_c) { \
            do { \
                packetType *packet = &record->packets[(u8)buffer]; \
                gte_ldv3c(record->vertices); \
                gte_rtpt(); \
                stsxy3Macro(packet); \
                gte_avsz3(); \
                gte_stszotz(&otz); \
                gte_nclip(); \
                gte_stopz(&opz1); \
                gte_ldv0(&record->vertices[3]); \
                gte_rtpt(); \
                gte_nclip(); \
                gte_stopz(&opz2); \
                if ((opz2 <= 0 || opz1 > 0) && otz > 0) { \
                    gte_stsxy0(&packet->fourthScreen); \
                    gpuLinkPacket(head, &packet->tag); \
                } \
                i++; \
                ++record; \
            } while (i < (countExpr)); \
        } \
    }

void drawTerrainBackground(GpuTag *head, const Matrix *view, s32 buffer) {
    Matrix translation;
    s32 otz, opz1, opz2;
    s32 i;

    PushMatrix();
    translation.t[0] = 0;
    translation.t[1] = 0;
    translation.t[2] = 0;
    SetTransMatrix(&translation);
    DRAW_BG_QUADS(BackgroundTexturedQuad, TexturedQuad, backgroundTexturedQuads, backgroundHeader->texturedCount, gte_stsxy3_ft4, vertex[3].screen);
    if (view->m[7] >= -3199)
        DRAW_BG_QUADS(BackgroundGouraudQuad, GouraudQuad, backgroundGouraudQuads, backgroundHeader->gouraudCount, gte_stsxy3_g4, vertex[3].screen.word);
    DRAW_BG_QUADS(BackgroundFlatQuad, FlatQuad, backgroundFlatQuads, backgroundHeader->flatCount, gte_stsxy3_f4, xy[6]);
    PopMatrix();
}
