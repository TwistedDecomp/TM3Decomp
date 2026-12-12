#ifndef TM3_CONTROLLER_LEGEND_H
#define TM3_CONTROLLER_LEGEND_H

#include "hud_frame.h"
#include "textured_quad.h"

typedef struct {
    u8 pad00[0x58];
    GpuTag orderingTable[0x800];
    u8 pad2058[0x20BC4 - 0x2058];
    GpuTag menuTags[3];
    RadarTile background[2];
    DrawModePacket backgroundMode;
    GouraudTexturedQuad logo;
    TexturedQuad logoOverlay;
    GouraudQuad titleBands[2];
    DrawModePacket titleMode;
    RadarTile titleBorder[4], whiteTiles[4], blackTiles[2];
    GouraudQuad bars[2];
    FlatQuad barShadows[2];
    GouraudLine lines[4];
    HudSprite sideSprite;
    DrawModePacket sideSpriteMode;
    GouraudQuad sidePanels[2];
    DrawModePacket sidePanelMode;
    u8 previewPackets[0x21C88 - 0x20E78];
    u8 pad21C88[0x23788 - 0x21C88];
} MenuFrame;

/* HUD and menu packets occupy the same storage in each display buffer. */
typedef union {
    HudFrame hud;
    MenuFrame menu;
} RenderBuffer;

void drawActiveMenu(RenderBuffer *frame);
extern RenderBuffer renderBuffers[2];
void configureViewportBuffers(RenderBuffer *buffers);
void initializeFrameBuffers(RenderBuffer *buffers);
extern RenderBuffer *advanceFrameBuffers(RenderBuffer *buffers);

typedef struct {
    const char *buttons;
    const char *label;
} LegendEntry;

typedef struct ControllerLegend {
    s32 count;
    LegendEntry entries[0];
} ControllerLegend;

void drawControllerLegend(RenderBuffer *frame, const ControllerLegend *legend);
s32 loadMenuImage(s32 index, const ControllerLegend *legend);

#endif
