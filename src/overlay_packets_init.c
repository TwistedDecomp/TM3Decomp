#include "gpu_packet_init.h"
#include "gpu_draw_mode.h"
#include "gpu_environment.h"
#include "hud_frame.h"
#include "battle_state.h"
#include "menu_primitives.h"
#include "tim_image.h"

typedef struct {
    u8 red, green, blue, code;
    s16 x, y;
} ByteColorVertex;

typedef struct {
    GpuTag tag;
    ByteColorVertex vertex[4];
} ByteColorQuad;

#define setByteColor(vertex, r, g, b) ((vertex).red = (r), (vertex).green = (g), (vertex).blue = (b))

typedef struct {
    DrawPacket draw;
    HudSprite sprite;
    DrawModePacket mode;
    ByteColorQuad background[2];
    RadarTile edges[3];
    ByteColorQuad foreground[2];
} OverlayPackets;

static inline void initializeQuad(ByteColorQuad *quad) {
    SetPolyG4((u8 *)quad);
    SetSemiTrans((u8 *)quad, 0);
}

struct OverlayFrame {
    u8 reserved00[0x18];
    DrawPacket source;
    u8 reserved[0x20AA8 - 0x18 - sizeof(DrawPacket)];
    OverlayPackets packets;
};

/*
 * Prepare a frame's overlay packets: a copy of the frame's draw packet, a
 * sprite sized from the texture placement at terrainTexturePlacements, its draw mode, two
 * blue-shaded background quads, three grey edge tiles and two foreground
 * quads. Element stores go through the element's address, as retail does.
 */
void initializeOverlayPackets(struct OverlayFrame *frame) {
    s32 i, j;

    frame->packets.draw = frame->source;
    SetSprt((u8 *)&frame->packets.sprite);
    SetShadeTex((u8 *)&frame->packets.sprite, 1);
    SetSemiTrans((u8 *)&frame->packets.sprite, 0);

    frame->packets.sprite.width = terrainTexturePlacements->nextU - terrainTexturePlacements->u + 1;
    frame->packets.sprite.height = terrainTexturePlacements->nextV - terrainTexturePlacements->v + 1;
    frame->packets.sprite.clut = terrainTexturePlacements->clut;
    frame->packets.sprite.u = terrainTexturePlacements->u;
    frame->packets.sprite.v = terrainTexturePlacements->v;
    SetDrawTPage(&frame->packets.mode, 0, gBattleState.options.drawDither, terrainTexturePlacements->texturePage);

    initializeQuad(&frame->packets.background[0]);
    setByteColor(frame->packets.background[0].vertex[0], 8, 8, 8);
    setByteColor(frame->packets.background[0].vertex[1], 8, 8, 8);
    setByteColor(frame->packets.background[0].vertex[2], 8, 8, 255);
    setByteColor(frame->packets.background[0].vertex[3], 8, 8, 255);

    initializeQuad(&frame->packets.background[1]);
    setByteColor(frame->packets.background[1].vertex[0], 8, 8, 255);
    setByteColor(frame->packets.background[1].vertex[1], 8, 8, 255);
    setByteColor(frame->packets.background[1].vertex[2], 8, 8, 8);
    setByteColor(frame->packets.background[1].vertex[3], 8, 8, 8);

    for (i = 0; i < 3; i++) {
        SetTile((u8 *)&frame->packets.edges[i]);
        SetSemiTrans((u8 *)&frame->packets.edges[i], 0);
        (&frame->packets.edges[i])->red = 128;
        (&frame->packets.edges[i])->green = 128;
        (&frame->packets.edges[i])->blue = 128;
    }
    frame->packets.edges[0].width = 1;
    frame->packets.edges[1].width = 1;
    frame->packets.edges[2].height = 1;
    frame->packets.edges[2].width = frame->packets.sprite.width - 2;

    for (j = 0; j < 2; j++) {
        SetPolyG4((u8 *)&frame->packets.foreground[j]);
        SetSemiTrans((u8 *)&frame->packets.foreground[j], 0);
        setByteColor((&frame->packets.foreground[j])->vertex[0], 0, 128, 255);
        setByteColor((&frame->packets.foreground[j])->vertex[1], 0, 255, 0);
        setByteColor((&frame->packets.foreground[j])->vertex[2], 0, 64, 127);
        setByteColor((&frame->packets.foreground[j])->vertex[3], 0, 127, 0);
    }
}
