#ifndef TM3_HUD_FRAME_H
#define TM3_HUD_FRAME_H

#include "menu_primitives.h"
#include "font_packets.h"
#include "gpu_environment.h"

typedef struct {
    GpuTag tag;
    u8 red, green, blue, code;
    u32 payload[2];
} HudPacket;

typedef struct {
    GpuTag tag;
    u32 color;
    s16 x0, y0, x1, y1;
} BorderLine;

typedef struct {
    BorderLine lines[4];
    GpuTag tileTag;
    u32 color;
    s16 tileX, tileY, width, height;
} MessagePanel;

typedef struct {
    GpuTag tag;
    u8 red, green, blue, code;
    s16 x, y, width, height;
} RadarTile;

typedef struct {
    HudSprite sprite;
    DrawModePacket drawMode;
} HudIcon;

typedef struct {
    HudIcon icon;
    GouraudQuad bar;
} HudIconBar;

typedef struct {
    DrawPacket drawPackets[2];
    u8 reserved80[0x500 - 0x80];
    HudIconBar rightBar, leftBar;
    RadarTile indicators[2];
    HudIcon radarIcon;
    RadarTile radarTiles[9];
    GouraudQuad radarBar;
    MessagePanel messages;
} PlayerHud;

typedef struct {
    s32 index;
    DisplayEnv display;
    DrawPacket drawPacket;
    union {
        u32 words[0x800];
        GpuTag tags[0x800];
    } orderingTable;
    u8 tilePackets[0x898][52];
    TextPacketBuffer text;
    RadarTile layoutPackets[4], tintPackets[2];
    union {
        GpuTag tag;
        DrawModePacket mode;
    } tintCommand;
    u8 field20AA8[0x20BD0 - 0x20AA8];
    HudPacket battlePackets[3];
    u8 field20C00[0x21C88 - 0x20C00];
    PlayerHud players[4];
} HudFrame;

void drawVehicleHud(HudFrame *frame, GpuTag *head, s32 player);
void drawVehicleHudText(HudFrame *frame, GpuTag *head, s32 player);
HudFrame *getActiveDrawFrame(void);
HudFrame *getActiveDisplayFrame(void);
void drawBattleOverlay(HudFrame *frame);
void drawHudMessagePanel(s32 player, HudFrame *frame, GpuTag *head);

struct MenuFrameLayout;
struct OverlayFrame;

void initializeHudFrame(HudFrame *frame);
void initializeMenuPackets(struct MenuFrameLayout *frame);
void initializeOverlayPackets(struct OverlayFrame *frame);
void drawRoundSummaryHud(HudFrame *frame);

#endif
