#include "terrain_background.h"

BackgroundTexturedQuad *backgroundTexturedQuads = 0;
u8 *backgroundRecordsEnd = 0;
TerrainBackgroundHeader *backgroundHeader = 0;
BackgroundGouraudQuad *backgroundGouraudQuads = 0;
BackgroundFlatQuad *backgroundFlatQuads = 0;
extern u8 emptyBackgroundHeader[];

void bindTerrainBackground(TerrainBackgroundHeader *data) {
    TerrainBackgroundHeader *header;
    u8 *cursor;

    if (data != 0) {
        backgroundHeader = data;
    } else {
        backgroundHeader = (TerrainBackgroundHeader *)emptyBackgroundHeader;
    }
    header = backgroundHeader;
    cursor = (u8 *)(header + 1);
    backgroundGouraudQuads = (BackgroundGouraudQuad *)cursor;
    cursor += header->gouraudCount * sizeof(*backgroundGouraudQuads);
    backgroundFlatQuads = (BackgroundFlatQuad *)cursor;
    cursor += header->flatCount * sizeof(*backgroundFlatQuads);
    backgroundTexturedQuads = (BackgroundTexturedQuad *)cursor;
    cursor += header->texturedCount * sizeof(*backgroundTexturedQuads);
    backgroundRecordsEnd = cursor;
}

void getTerrainBackgroundColor(u8 *red, u8 *green, u8 *blue) {
    if (backgroundHeader->red || backgroundHeader->green || backgroundHeader->blue) {
        *red = backgroundHeader->red;
        *green = backgroundHeader->green;
        *blue = backgroundHeader->blue;
        return;
    }
    *red = 0x32;
    *green = 0x36;
    *blue = 0x37;
}
