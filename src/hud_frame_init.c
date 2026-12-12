#include "gpu_packet_init.h"
#include "font_data.h"
#include "map_settings.h"
#include "viewport_layout.h"
#include "tim_image.h"
#include "battle_state.h"
#include "hud_frame.h"

typedef struct {
    u8 red, green, blue, code;
    s16 x, y;
} ByteColorVertex;

typedef struct {
    GpuTag tag;
    ByteColorVertex vertex[4];
} ByteColorQuad;

extern u16 viewportWidth;
extern u16 viewportHeight;

#define SET_FONT(font, tex) \
    ((font).page = (tex).texturePage, \
     (font).clut = (tex).clut, \
     (font).u = (tex).u, \
     (font).v = (tex).v)

#define SET_RGB0(p, r, g, b) \
    ((p)->red = (r), (p)->green = (g), (p)->blue = (b))

#define SET_XY0(p, _x, _y) \
    ((p)->x = (_x), (p)->y = (_y))

#define SET_WH(p, _w, _h) \
    ((p)->width = (_w), (p)->height = (_h))

#define SET_SEMI_TRANS(p, abe) \
    ((abe) ? ((p)->code |= 2) : ((p)->code &= ~2))

#define SET_VERTEX_RGB(v, r, g, b) \
    ((v).red = (r), (v).green = (g), (v).blue = (b))

#define SET_QUAD_RGB(p, r0, g0, b0, r1, g1, b1, r2, g2, b2, r3, g3, b3) \
    (SET_VERTEX_RGB((p)->vertex[0], r0, g0, b0), \
     SET_VERTEX_RGB((p)->vertex[1], r1, g1, b1), \
     SET_VERTEX_RGB((p)->vertex[2], r2, g2, b2), \
     SET_VERTEX_RGB((p)->vertex[3], r3, g3, b3))

#define SET_XY4(p, x0, y0, x1, y1, x2, y2, x3, y3) \
    ((p)->vertex[0].x = (x0), (p)->vertex[0].y = (y0), \
     (p)->vertex[1].x = (x1), (p)->vertex[1].y = (y1), \
     (p)->vertex[2].x = (x2), (p)->vertex[2].y = (y2), \
     (p)->vertex[3].x = (x3), (p)->vertex[3].y = (y3))

#define SET_XYWH(p, _x, _y, _w, _h) \
    SET_XY4(p, _x, _y, (_x) + (_w), _y, _x, (_y) + (_h), (_x) + (_w), (_y) + (_h))

#define INIT_ICON(icon, idx) \
    { \
        SetSprt((u8 *)&(icon).sprite); \
        SetShadeTex((u8 *)&(icon).sprite, 1); \
        SetSemiTrans((u8 *)&(icon).sprite, 1); \
        (icon).sprite.width = terrainTexturePlacements[idx].nextU - terrainTexturePlacements[idx].u + 1; \
        (icon).sprite.height = terrainTexturePlacements[idx].nextV - terrainTexturePlacements[idx].v + 1; \
        (icon).sprite.u = terrainTexturePlacements[idx].u; \
        (icon).sprite.v = terrainTexturePlacements[idx].v; \
        (icon).sprite.clut = terrainTexturePlacements[idx].clut; \
        SetDrawTPage(&(icon).drawMode, 0, gBattleState.options.drawDither, terrainTexturePlacements[idx].texturePage); \
    }

void initializeHudFrame(HudFrame *frame) {
    const ViewportLayoutTable **tables = viewportLayoutTables;
    s32 layoutTable = gBattleState.viewportCount - 1;
    ViewportLayout *layout = (ViewportLayout *)&tables[layoutTable]->layouts[gBattleState.layoutIndex[layoutTable]];
    s32 i, tint, indicator, radarTile, line;
    s32 player;

    for (i = 0; i < layout->packetCount; i++) {
        SetTile((u8 *)&frame->layoutPackets[i]);
        SET_RGB0(&frame->layoutPackets[i], 0, 0, 0);
        SET_XY0(&frame->layoutPackets[i],
                layout->placements[i].layoutRect.x,
                layout->placements[i].layoutRect.y);
        SET_WH(&frame->layoutPackets[i],
               layout->placements[i].layoutRect.width,
               layout->placements[i].layoutRect.height);
    }

    for (i = 0; i < 512; i++) {
        SetSprt((u8 *)&frame->text.sprites[i]);
        SetShadeTex((u8 *)&frame->text.sprites[i], 0);
    }

    SET_FONT(menuTextFont.font, terrainTexturePlacements[3]);
    SET_FONT(largeTextFont.font, terrainTexturePlacements[2]);
    SET_FONT(controllerIconFont, terrainTexturePlacements[5]);
    SET_FONT(hudSmallFont, terrainTexturePlacements[4]);
    SET_FONT(hudDigitFont, terrainTexturePlacements[1]);

    initializeOverlayPackets((struct OverlayFrame *)frame);
    initializeMenuPackets((struct MenuFrameLayout *)frame);

    for (tint = 0; tint < 2; tint++) {
        SetTile((u8 *)&frame->tintPackets[tint]);
        SetSemiTrans((u8 *)&frame->tintPackets[tint], 1);
        SET_RGB0(&frame->tintPackets[tint],
                 activeMapSettings->backgroundColor[0],
                 activeMapSettings->backgroundColor[1],
                 activeMapSettings->backgroundColor[2]);
        SET_WH(&frame->tintPackets[tint], 320, 240);
        SET_XY0(&frame->tintPackets[tint], 0, 0);
    }
    SetDrawTPage(&frame->tintCommand.mode, 0, gBattleState.options.drawDither, 0x60);

    for (player = 0; player < 4; player++) {
        INIT_ICON(frame->players[player].rightBar.icon, 6);
        frame->players[player].rightBar.icon.sprite.x = viewportWidth - 70;
        frame->players[player].rightBar.icon.sprite.y = viewportHeight - 56;

        SetPolyG4((u8 *)&frame->players[player].rightBar.bar);
        SetSemiTrans((u8 *)&frame->players[player].rightBar.bar, 0);
        SET_QUAD_RGB((ByteColorQuad *)&frame->players[player].rightBar.bar,
                     96, 96, 192,
                     192, 192, 255,
                     96, 96, 192,
                     192, 192, 255);
        SET_XYWH((ByteColorQuad *)&frame->players[player].rightBar.bar,
                 (viewportWidth - 20) + 3, (viewportHeight - 56) + 3, 4, 25);

        INIT_ICON(frame->players[player].leftBar.icon, 7);
        frame->players[player].leftBar.icon.sprite.x = 10;
        frame->players[player].leftBar.icon.sprite.y = viewportHeight - 41;

        SetPolyG4((u8 *)&frame->players[player].leftBar.bar);
        SetSemiTrans((u8 *)&frame->players[player].leftBar.bar, 0);
        SET_QUAD_RGB((ByteColorQuad *)&frame->players[player].leftBar.bar,
                     255, 255, 0,
                     0, 255, 0,
                     128, 128, 0,
                     0, 128, 0);
        SET_XYWH((ByteColorQuad *)&frame->players[player].leftBar.bar,
                 13, (viewportHeight - 24) + 3, 48, 6);

        for (indicator = 0; indicator < 2; indicator++) {
            SetTile((u8 *)&frame->players[player].indicators[indicator]);
            SET_XY0(&frame->players[player].indicators[indicator], 14 + 6 * indicator, viewportHeight - 30);
            SET_WH(&frame->players[player].indicators[indicator], 5, 5);
        }

        INIT_ICON(frame->players[player].radarIcon, 8);
        frame->players[player].radarIcon.sprite.x = 10;
        frame->players[player].radarIcon.sprite.y = 12;

        SetPolyG4((u8 *)&frame->players[player].radarBar);
        SetSemiTrans((u8 *)&frame->players[player].radarBar, 0);
        SET_QUAD_RGB((ByteColorQuad *)&frame->players[player].radarBar,
                     255, 255, 0,
                     0, 255, 0,
                     128, 128, 0,
                     0, 128, 0);
        SET_XYWH((ByteColorQuad *)&frame->players[player].radarBar, 14, 15, 77, 7);

        for (radarTile = 0; radarTile < 9; radarTile++) {
            SetTile((u8 *)&frame->players[player].radarTiles[radarTile]);
            SET_WH(&frame->players[player].radarTiles[radarTile], 2, 2);
        }
        SET_RGB0(&frame->players[player].radarTiles[8], 255, 255, 255);
        SET_WH(&frame->players[player].radarTiles[8], 2, 2);
        SET_XY0(&frame->players[player].radarTiles[8], 33, 48);
        SET_SEMI_TRANS(&frame->players[player].radarTiles[8], 1);

        SetTile((u8 *)&frame->players[player].messages.tileTag);
        SetSemiTrans((u8 *)&frame->players[player].messages.tileTag, 1);
        SET_RGB0((RadarTile *)&frame->players[player].messages.tileTag, 0, 0, 0);
        SET_XY0((RadarTile *)&frame->players[player].messages.tileTag, 102, 14);

        for (line = 0; line < 4; line++) {
            SetTile((u8 *)&frame->players[player].messages.lines[line]);
            SetSemiTrans((u8 *)&frame->players[player].messages.lines[line], 1);
            SET_RGB0((RadarTile *)&frame->players[player].messages.lines[line], 255, 255, 255);
        }

        SET_XY0((RadarTile *)&frame->players[player].messages.lines[0], 101, 12);
        frame->players[player].messages.lines[0].y1 = 2;
        frame->players[player].messages.lines[1].y0 = 13;
        frame->players[player].messages.lines[1].x1 = 2;
        frame->players[player].messages.lines[2].x0 = 101;
        frame->players[player].messages.lines[2].y1 = 2;
        SET_XY0((RadarTile *)&frame->players[player].messages.lines[3], 100, 13);
        frame->players[player].messages.lines[3].x1 = 2;
    }
}
