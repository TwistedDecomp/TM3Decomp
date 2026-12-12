#include "gpu_packet_init.h"
#include "cheat_codes.h"
#include "front_end_menus.h"
#include "font_data.h"
#include "map_settings.h"
#include "battle_state.h"
#include "gpu_draw_mode.h"
#include "gpu_image.h"
#include "hud_frame.h"
#include "textured_quad.h"
#include "level_preview.h"
#include "tim_image.h"

/* Tentative small-data definitions matching retail GP-relative accesses. */
s32 previewLightsNeedInit;
s16 previewLightX[4], previewLightY[4], previewLightZ[4], previewLightScale[4];
TransformAxis previewLightRed, previewLightGreen, previewLightBlue;
TexturePlacement *menuTexturePlacements;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    u8 r1, g1, b1, p1;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    u8 r2, g2, b2, p2;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad2;
    u8 r3, g3, b3, p3;
    s16 x3, y3;
    u8 u3, v3;
    u16 pad3;
} PolyGT4;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 u0, v0;
    u16 clut;
    s16 x1, y1;
    u8 u1, v1;
    u16 tpage;
    s16 x2, y2;
    u8 u2, v2;
    u16 pad1;
    s16 x3, y3;
    u8 u3, v3;
    u16 pad2;
} PolyFT4;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 r1, g1, b1, pad1;
    s16 x1, y1;
    u8 r2, g2, b2, pad2;
    s16 x2, y2;
    u8 r3, g3, b3, pad3;
    s16 x3, y3;
} PolyG4;

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    u8 r1, g1, b1, p1;
    s16 x1, y1;
} LineG2;

struct MenuFrameLayout {
    u8 pad00[0x58];
    GpuTag orderingTable[0x800];
    u8 pad2058[0x20BC4 - 0x2058];
    GpuTag menuTags[3];
    RadarTile background[2];
    DrawModePacket backgroundMode;
    PolyGT4 logo;
    PolyFT4 logoOverlay;
    PolyG4 titleBands[2];
    DrawModePacket titleMode;
    RadarTile titleBorder[4], whiteTiles[4], blackTiles[2];
    PolyG4 bars[2];
    FlatQuad barShadows[2];
    LineG2 lines[4];
    HudSprite sideSprite;
    DrawModePacket sideSpriteMode;
    PolyG4 sidePanels[2];
    DrawModePacket sidePanelMode;
};





#define setUVWH(p, u, v, w, h) \
    (p)->u0 = (u),       (p)->v0 = (v),       \
    (p)->u1 = (u) + (w), (p)->v1 = (v),       \
    (p)->u2 = (u),       (p)->v2 = (v) + (h), \
    (p)->u3 = (u) + (w), (p)->v3 = (v) + (h)

#define setXYWH(p, x, y, w, h) \
    (p)->x0 = (x),       (p)->y0 = (y),       \
    (p)->x1 = (x) + (w), (p)->y1 = (y),       \
    (p)->x2 = (x),       (p)->y2 = (y) + (h), \
    (p)->x3 = (x) + (w), (p)->y3 = (y) + (h)

#define setXY2(p, _x0, _y0, _x1, _y1) \
    (p)->x0 = (_x0), (p)->y0 = (_y0), \
    (p)->x1 = (_x1), (p)->y1 = (_y1)

#define setTileRGB(p, r, g, b) ((p)->red = (r), (p)->green = (g), (p)->blue = (b))

#define setRGB0(p, r, g, b) ((p)->r0 = (r), (p)->g0 = (g), (p)->b0 = (b))
#define setRGB1(p, r, g, b) ((p)->r1 = (r), (p)->g1 = (g), (p)->b1 = (b))
#define setRGB2(p, r, g, b) ((p)->r2 = (r), (p)->g2 = (g), (p)->b2 = (b))
#define setRGB3(p, r, g, b) ((p)->r3 = (r), (p)->g3 = (g), (p)->b3 = (b))

void initializeMenuPackets(struct MenuFrameLayout *frame) {
    TexturePlacement *texture;
    s32 width, height;
    s32 i, j;

    if (previewLightsNeedInit != 0) {
        previewLightsNeedInit = 0;
        previewLightX[0] = 1;
        previewLightX[1] = 0;
        previewLightX[2] = -1;
        previewLightY[0] = 1;
        previewLightY[1] = 1;
        previewLightY[2] = -1;
        previewLightZ[0] = 0;
        previewLightZ[1] = 0;
        previewLightZ[2] = 0;
        previewLightScale[0] = 0xB00;
        previewLightScale[1] = 0;
        previewLightScale[2] = 0x188A;
        previewLightRed.x = 0xB05;
        previewLightRed.y = 0;
        previewLightRed.z = 0x75;
        previewLightGreen.x = 0x1C0;
        previewLightGreen.y = 0x1000;
        previewLightGreen.z = 0x2B3;
        previewLightBlue.x = 0;
        previewLightBlue.y = 0;
        previewLightBlue.z = 0xE7F;
    }

    SetTile((u8 *)&frame->background[0]);
    SetSemiTrans(&frame->background[0], 1);
    frame->background[0].red = activeMapSettings->backgroundColor[0];
    frame->background[0].green = activeMapSettings->backgroundColor[1];
    frame->background[0].blue = activeMapSettings->backgroundColor[2];
    frame->background[0].x = 0;
    frame->background[0].y = 0;
    frame->background[0].width = 0x140;
    frame->background[0].height = 0xF0;
    frame->background[1] = frame->background[0];
    SetDrawTPage(&frame->backgroundMode, 0, gBattleState.options.drawDither, 0);

    SetPolyGT4((u8 *)&frame->logo);
    if (gBattleState.battleMode != 2) {
        texture = terrainTexturePlacements;
    } else {
        texture = &menuTexturePlacements[1];
    }

    frame->logo.clut = texture->clut;
    frame->logo.tpage = texture->texturePage;
    width = (texture->nextU - texture->u) + 1;
    height = (texture->nextV - texture->v) + 1;
    setUVWH(&frame->logo, texture->u, texture->v, width, height);

    if (gBattleState.battleMode != 2) {
        if (isCheatEnabled(CHEAT_LARGE_BATTLE_LOGO) != 0) {
            width *= 3;
            height *= 2;
        }
    }

    setXYWH(&frame->logo, 160 - width / 2, 60 - height / 2, width + 1, height + 1);

    menuCornerColors[0].current[0] = menuCornerColors[0].target[0] = 0;
    menuCornerColors[0].current[1] = menuCornerColors[0].target[1] = 0;
    menuCornerColors[0].current[2] = menuCornerColors[0].target[2] = 0;
    menuCornerColors[1].current[0] = menuCornerColors[1].target[0] = 0;
    menuCornerColors[1].current[1] = menuCornerColors[1].target[1] = 0;
    menuCornerColors[1].current[2] = menuCornerColors[1].target[2] = 0;
    menuCornerColors[2].current[0] = menuCornerColors[2].target[0] = 0;
    menuCornerColors[2].current[1] = menuCornerColors[2].target[1] = 0;
    menuCornerColors[2].current[2] = menuCornerColors[2].target[2] = 0;
    menuCornerColors[3].current[0] = menuCornerColors[3].target[0] = 0;
    menuCornerColors[3].current[1] = menuCornerColors[3].target[1] = 0;
    menuCornerColors[3].current[2] = menuCornerColors[3].target[2] = 0;

    SetPolyFT4((u8 *)&frame->logoOverlay);
    SetSemiTrans(&frame->logoOverlay, 1);
    setRGB0(&frame->logoOverlay, 0, 0, 0);
    frame->logoOverlay.clut = texture->clut;
    frame->logoOverlay.tpage = texture->texturePage;
    setUVWH(&frame->logoOverlay, texture->u, texture->v, width, height);
    frame->logoOverlay.x0 = frame->logo.x0 + 4;
    frame->logoOverlay.y0 = frame->logo.y0 + 3;
    frame->logoOverlay.x1 = frame->logo.x1 + 4;
    frame->logoOverlay.y1 = frame->logo.y1 + 3;
    frame->logoOverlay.x2 = frame->logo.x2 + 4;
    frame->logoOverlay.y2 = frame->logo.y2 + 3;
    frame->logoOverlay.x3 = frame->logo.x3 + 4;
    frame->logoOverlay.y3 = frame->logo.y3 + 3;

    SetPolyG4((u8 *)&frame->titleBands[0]);
    SetSemiTrans(&frame->titleBands[0], 1);
    setRGB0(&frame->titleBands[0],
            activeMapSettings->titleBandColors[0][0],
            activeMapSettings->titleBandColors[0][1],
            activeMapSettings->titleBandColors[0][2]);
    setRGB1(&frame->titleBands[0],
            activeMapSettings->titleBandColors[0][0],
            activeMapSettings->titleBandColors[0][1],
            activeMapSettings->titleBandColors[0][2]);
    setRGB2(&frame->titleBands[0],
            activeMapSettings->titleBandColors[1][0],
            activeMapSettings->titleBandColors[1][1],
            activeMapSettings->titleBandColors[1][2]);
    setRGB3(&frame->titleBands[0],
            activeMapSettings->titleBandColors[1][0],
            activeMapSettings->titleBandColors[1][1],
            activeMapSettings->titleBandColors[1][2]);

    SetPolyG4((u8 *)&frame->titleBands[1]);
    SetSemiTrans(&frame->titleBands[1], 1);
    setRGB0(&frame->titleBands[1],
            activeMapSettings->titleBandColors[2][0],
            activeMapSettings->titleBandColors[2][1],
            activeMapSettings->titleBandColors[2][2]);
    setRGB1(&frame->titleBands[1],
            activeMapSettings->titleBandColors[2][0],
            activeMapSettings->titleBandColors[2][1],
            activeMapSettings->titleBandColors[2][2]);
    setRGB2(&frame->titleBands[1],
            activeMapSettings->titleBandColors[3][0],
            activeMapSettings->titleBandColors[3][1],
            activeMapSettings->titleBandColors[3][2]);
    setRGB3(&frame->titleBands[1],
            activeMapSettings->titleBandColors[3][0],
            activeMapSettings->titleBandColors[3][1],
            activeMapSettings->titleBandColors[3][2]);

    SetDrawTPage(&frame->titleMode, 0, gBattleState.options.drawDither, GetTPage(0, 0, 0, 0));

    for (i = 0; i < 4; i++) {
        SetTile((u8 *)&frame->titleBorder[i]);
        SetSemiTrans(&frame->titleBorder[i], 0);
        setTileRGB(&frame->titleBorder[i],
                   activeMapSettings->titleBandColors[1][0],
                   activeMapSettings->titleBandColors[1][1],
                   activeMapSettings->titleBandColors[1][2]);
    }

    SetTile((u8 *)&frame->blackTiles[0]);
    SetSemiTrans(&frame->blackTiles[0], 0);
    setTileRGB(&frame->blackTiles[0], 0, 0, 0);

    SetTile((u8 *)&frame->blackTiles[1]);
    SetSemiTrans(&frame->blackTiles[1], 1);
    setTileRGB(&frame->blackTiles[1], 0, 0, 0);

    for (i = 0; i < 4; i++) {
        SetTile((u8 *)&frame->whiteTiles[i]);
        SetSemiTrans(&frame->whiteTiles[i], 0);
        setTileRGB(&frame->whiteTiles[i], 0xFF, 0xFF, 0xFF);
    }

    frame->whiteTiles[2].height = 2;
    frame->whiteTiles[0].height = 2;
    frame->whiteTiles[3].width = 2;
    frame->whiteTiles[1].width = 2;

    for (j = 0; j < 2; j++) {
        SetPolyG4((u8 *)&frame->bars[j]);
        setRGB0(&frame->bars[j], 0xDC, 0, 0);
        setRGB1(&frame->bars[j], 0xDC, 0x40, 0);
        setRGB2(&frame->bars[j], 0x37, 0, 0);
        setRGB3(&frame->bars[j], 0x37, 0x10, 0);
    }

    for (i = 0; i < 4; i++) {
        SetLineG2((u8 *)&frame->lines[i]);
        setRGB0(&frame->lines[i], menuFrameLines[i].r0, menuFrameLines[i].g0, menuFrameLines[i].b0);
        setRGB1(&frame->lines[i], menuFrameLines[i].r1, menuFrameLines[i].g1, menuFrameLines[i].b1);
        setXY2(&frame->lines[i], menuFrameLines[i].x0, menuFrameLines[i].y0, menuFrameLines[i].x1, menuFrameLines[i].y1);
    }

    menuIconFont.page = terrainTexturePlacements[24].texturePage;
    menuIconFont.clut = terrainTexturePlacements[24].clut;
    menuIconFont.u = terrainTexturePlacements[24].u;
    menuIconFont.v = terrainTexturePlacements[24].v;

    if (gBattleState.battleMode == 2) {
        SetSprt((u8 *)&frame->sideSprite);
        SetShadeTex(&frame->sideSprite, 1);
        frame->sideSprite.width = (menuTexturePlacements->nextU - menuTexturePlacements->u) + 1;
        frame->sideSprite.height = (menuTexturePlacements->nextV - menuTexturePlacements->v) + 1;
        frame->sideSprite.u = menuTexturePlacements->u;
        frame->sideSprite.v = menuTexturePlacements->v;
        frame->sideSprite.clut = menuTexturePlacements->clut;
        SetDrawTPage(&frame->sideSpriteMode, 0, gBattleState.options.drawDither, menuTexturePlacements->texturePage);
        frame->sideSprite.x = 0;
        frame->sideSprite.y = 0;

        SetPolyG4((u8 *)&frame->sidePanels[0]);
        SetSemiTrans(&frame->sidePanels[0], 1);
        setXYWH(&frame->sidePanels[0], 0x98, 0, 8, 0xF0);
        setRGB0(&frame->sidePanels[0], 0, 0, 0);
        setRGB1(&frame->sidePanels[0], 0x80, 0x80, 0x80);
        setRGB2(&frame->sidePanels[0], 0, 0, 0);
        setRGB3(&frame->sidePanels[0], 0x80, 0x80, 0x80);

        SetPolyG4((u8 *)&frame->sidePanels[1]);
        SetSemiTrans(&frame->sidePanels[1], 1);
        setXYWH(&frame->sidePanels[1], 0xA0, 0, 8, 0xF0);
        setRGB0(&frame->sidePanels[1], 0x20, 0x20, 0x20);
        setRGB1(&frame->sidePanels[1], 0, 0, 0);
        setRGB2(&frame->sidePanels[1], 0x20, 0x20, 0x20);
        setRGB3(&frame->sidePanels[1], 0, 0, 0);

        SetDrawTPage(&frame->sidePanelMode, 0, gBattleState.options.drawDither, GetTPage(0, 2, 0, 0));
    }
}
