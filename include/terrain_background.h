#ifndef TM3_TERRAIN_BACKGROUND_H
#define TM3_TERRAIN_BACKGROUND_H

#include "menu_primitives.h"
#include "textured_quad.h"
#include "psyq_matrix.h"

typedef struct {
    u8 gouraudCount, flatCount, texturedCount, reserved03;
    u8 red, green, blue, reserved07;
} TerrainBackgroundHeader;

typedef struct {
    MapVertex vertices[4];
    GouraudQuad packets[4];
} BackgroundGouraudQuad;

typedef struct {
    MapVertex vertices[4];
    FlatQuad packets[4];
} BackgroundFlatQuad;

typedef struct {
    MapVertex vertices[4];
    TexturedQuad packets[4];
    u32 trailingWord;
} BackgroundTexturedQuad;

void bindTerrainBackground(TerrainBackgroundHeader *data);
void getTerrainBackgroundColor(u8 *red, u8 *green, u8 *blue);
void drawTerrainBackground(GpuTag *head, const Matrix *view, s32 buffer);

#endif
