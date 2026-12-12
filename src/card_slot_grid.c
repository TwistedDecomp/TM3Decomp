#include "gpu_packet_init.h"
#include "battle_state.h"
#include "card_packet_storage.h"
#include "gpu_draw_mode.h"

#define setFlatQuad(p) ((p)->tag.length = 5, (p)->code = 0x28)
#define setTileCode(p) ((p)->tag.length = 3, (p)->code = 0x60)
#define setPacketColor(p, r, g, b) ((p)->red = (r), (p)->green = (g), (p)->blue = (b))
#define setQuadRect(p, _x, _y, _w, _h) \
    ((p)->xy[0] = (_x), (p)->xy[1] = (_y), (p)->xy[2] = (_x) + (_w), (p)->xy[3] = (_y), \
     (p)->xy[4] = (_x), (p)->xy[5] = (_y) + (_h), (p)->xy[6] = (_x) + (_w), (p)->xy[7] = (_y) + (_h))

s32 cardSelectionPulseAngle = 0;
u32 cardFileHeaderReadMask;
extern CardGridPacket cardGridPackets[2][15];
extern CardIconTile cardGridBackdropTiles[2][15], cardGridSelectionTiles[2];
extern s32 rsin(s32 angle);
extern s32 rcos(s32 angle);

/*
 * Draw the 15-slot memory card grid. Loaded state-5 slots show their animated
 * save icon over a black tile; other loaded slots draw as flat grey-blue quads
 * and empty slots as flat blue quads. The selected slot pulses and gets a
 * pulsing red border tile behind it.
 */
void drawCardSlotGrid(s32 left, s32 top, s32 columns, s32 gapX, s32 gapY, s32 selected,
                   TexturePlacement *placements, s32 buffer, GpuTag *head) {
    s32 slot;
    s32 width = 16;
    s32 height = 16;

    for (slot = 0; slot < 15; slot++) {
        s32 x = left + (slot % columns) * (gapX + width);
        s32 y = top + (slot / columns) * (gapY + height);
        s32 light;
        s32 loaded;

        if (slot == selected) {
            cardSelectionPulseAngle = (cardSelectionPulseAngle + 0x111u) & 0xFFF;
            light = 4096 + rsin(cardSelectionPulseAngle) * 75 / 100;
        } else {
            light = 4096;
        }
        loaded = cardFileHeaderReadMask & (0x80000000u >> slot);
        if (loaded) {
            if ((cardDirectoryEntries[slot].allocationState >> 4) == 5) {
                u8 frameOffset = (cardIconAnimationTicks[slot] >> 3) * 16;

                SetSprt((u8 *)&cardGridPackets[buffer][slot].textured.sprite);
                setPacketColor(&cardGridPackets[buffer][slot].textured.sprite,
                               (light * 127) >> 12, (light * 127) >> 12, (light * 127) >> 12);
                cardGridPackets[buffer][slot].textured.sprite.x = x;
                cardGridPackets[buffer][slot].textured.sprite.y = y;
                cardGridPackets[buffer][slot].textured.sprite.width = width;
                cardGridPackets[buffer][slot].textured.sprite.height = height;
                cardGridPackets[buffer][slot].textured.sprite.u = placements[slot].u;
                cardGridPackets[buffer][slot].textured.sprite.v = placements[slot].v + frameOffset;
                cardGridPackets[buffer][slot].textured.sprite.clut = placements[slot].clut;
                SetDrawTPage(&cardGridPackets[buffer][slot].textured.mode.packet, 0,
                             gBattleState.options.drawDither, placements[slot].texturePage);
                gpuLinkPacket(head, &cardGridPackets[buffer][slot].textured.sprite.tag);
                gpuLinkPacket(head, &cardGridPackets[buffer][slot].textured.mode.tag);

                setTileCode(&cardGridBackdropTiles[buffer][slot]);
                setPacketColor(&cardGridBackdropTiles[buffer][slot], 0, 0, 0);
                cardGridBackdropTiles[buffer][slot].x = x;
                cardGridBackdropTiles[buffer][slot].y = y;
                cardGridBackdropTiles[buffer][slot].width = width;
                cardGridBackdropTiles[buffer][slot].height = height;
                gpuLinkPacket(head, &cardGridBackdropTiles[buffer][slot].tag);
            } else {
                setFlatQuad(&cardGridPackets[buffer][slot].flat);
                setPacketColor(&cardGridPackets[buffer][slot].flat,
                               (light * 108) >> 12, (light * 108) >> 12, (light * 127) >> 12);
                setQuadRect(&cardGridPackets[buffer][slot].flat, x, y, width, height);
                gpuLinkPacket(head, &cardGridPackets[buffer][slot].flat.tag);
            }
        } else {
            setFlatQuad(&cardGridPackets[buffer][slot].flat);
            setPacketColor(&cardGridPackets[buffer][slot].flat, 0, 0, (light * 127) >> 12);
            setQuadRect(&cardGridPackets[buffer][slot].flat, x, y, width, height);
            gpuLinkPacket(head, &cardGridPackets[buffer][slot].flat.tag);
        }
        if (slot == selected) {
            light = 4096 + rcos(cardSelectionPulseAngle) * 33 / 100;
            setTileCode(&cardGridSelectionTiles[buffer]);
            setPacketColor(&cardGridSelectionTiles[buffer], (light * 191) >> 12, 0, 0);
            cardGridSelectionTiles[buffer].x = x - 3;
            cardGridSelectionTiles[buffer].y = y - 3;
            cardGridSelectionTiles[buffer].width = width + 6;
            cardGridSelectionTiles[buffer].height = height + 6;
            gpuLinkPacket(head, &cardGridSelectionTiles[buffer].tag);
        }
        if (buffer & 1)
            advanceCardIcon(slot);
    }
}
