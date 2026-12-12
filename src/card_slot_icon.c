#include "gpu_packet_init.h"
#include "card_packet_storage.h"

u32 cardFileHeaderReadMask;

/* The SDK's primitive setters, spelled for these packet types. Each is a
 * sequence of direct member assignments. */
#define setFlatQuad(p) ((p)->tag.length = 5, (p)->code = 0x28)
#define setTileCode(p) ((p)->tag.length = 3, (p)->code = 0x60)
#define setPacketColor(p, r, g, b) ((p)->red = (r), (p)->green = (g), (p)->blue = (b))
#define setQuadRect(p, x, y, w, h) \
    ((p)->xy[0] = (x), (p)->xy[1] = (y), (p)->xy[2] = (x) + (w), (p)->xy[3] = (y), \
     (p)->xy[4] = (x), (p)->xy[5] = (y) + (h), (p)->xy[6] = (x) + (w), (p)->xy[7] = (y) + (h))

extern CardSlotPacket cardSlotPackets[2];
extern CardIconTile cardSlotBackdropTiles[2];

static inline s32 cardIconTextureV(s32 slot, const TexturePlacement *place) {
    return place->v + (cardIconAnimationTicks[slot] >> 3) * 16;
}

/*
 * Draw one memory card slot. A loaded slot whose directory entry is in state 5
 * shows the current frame of its save icon over a black tile; any other
 * loaded slot is a flat grey-blue quad and an empty slot a flat blue one. On
 * odd buffers the slot's icon animation advances.
 */
void drawCardSlotIcon(s32 x, s32 y, s32 slot, s32 width, s32 height, TexturePlacement *placements,
                   s32 buffer, GpuTag *head) {

    s32 loaded = cardFileHeaderReadMask & (0x80000000u >> slot);

    if (loaded) {
        if ((cardDirectoryEntries[slot].allocationState >> 4) == 5) {
            CardIconQuad *quad = &cardSlotPackets[buffer].textured;
            TexturePlacement *place;

            SetPolyFT4((u8 *)quad);
            quad->vertex[0].x = x;
            quad->vertex[0].y = y;
            quad->vertex[1].x = (u32)x + width;
            quad->vertex[1].y = y;
            quad->vertex[2].x = x;
            quad->vertex[2].y = (u32)y + height;
            quad->vertex[3].x = (u32)x + width;
            quad->vertex[3].y = (u32)y + height;
            quad->code |= 1;

            /* Index first: retail scales the slot into the register that
             * then receives the pointer. */
            place = (TexturePlacement *)(slot * sizeof(TexturePlacement) + (u32)placements);
            quad->vertex[0].u = place->u;
            quad->vertex[0].v = cardIconTextureV(slot, place);
            quad->vertex[1].u = place->u + 15;
            quad->vertex[1].v = cardIconTextureV(slot, place);
            quad->vertex[2].u = place->u;
            quad->vertex[2].v = cardIconTextureV(slot, place) + 15;
            quad->vertex[3].u = place->u + 15;
            quad->vertex[3].v = cardIconTextureV(slot, place) + 15;
            quad->vertex[0].page = place->clut;
            quad->vertex[1].page = place->texturePage;
            gpuLinkPacket(head, &quad->tag);

            setTileCode(&cardSlotBackdropTiles[buffer]);
            setPacketColor(&cardSlotBackdropTiles[buffer], 0, 0, 0);
            cardSlotBackdropTiles[buffer].x = x;
            cardSlotBackdropTiles[buffer].y = y;
            cardSlotBackdropTiles[buffer].width = width;
            cardSlotBackdropTiles[buffer].height = height;
            gpuLinkPacket(head, &cardSlotBackdropTiles[buffer].tag);
        } else {
            setFlatQuad(&cardSlotPackets[buffer].flat);
            setPacketColor(&cardSlotPackets[buffer].flat, 108, 108, 127);
            setQuadRect(&cardSlotPackets[buffer].flat, x, y, width, height);
            gpuLinkPacket(head, &cardSlotPackets[buffer].flat.tag);
        }
    } else {
        setFlatQuad(&cardSlotPackets[buffer].flat);
        setPacketColor(&cardSlotPackets[buffer].flat, 0, 0, 127);
        setQuadRect(&cardSlotPackets[buffer].flat, x, y, width, height);
        gpuLinkPacket(head, &cardSlotPackets[buffer].flat.tag);
    }
    if (buffer & 1)
        advanceCardIcon(slot);
}
