#ifndef TM3_MAP_SPRITE_APPEARANCE_H
#define TM3_MAP_SPRITE_APPEARANCE_H

#include "textured_quad.h"

typedef struct {
    u8 left, top;
    u16 clut;
    u8 right, bottom;
    u16 page;
} MapSpriteFrame;

extern MapSpriteFrame *mapSpriteFrames;

/* The frame selector writes the components. Each draw copies the same
 * bytes as one color word and four packed texture coordinates. */
typedef union {
    struct {
        u8 red, green, blue, command;
        u8 u0, v0;
        u16 clut;
        u8 u1, v1;
        u16 page;
        u8 u2, v2, u3, v3;
    } bytes;
    struct {
        u32 color;
        QuadTexture texture;
    } packet;
} MapSpriteAppearance;

#define MAP_SPRITE_FRAME_AT(index) \
    ((const MapSpriteFrame *)((u32)(index) * sizeof(MapSpriteFrame) + (u32)mapSpriteFrames))

/* A horizontal flip swaps the left and right texture edges. The moving
 * variant reloads the first edge after selecting its blend mode. */
#define SET_MAP_SPRITE_UV(sprite, index, firstFrame) { \
    u8 u, v; \
    if ((sprite)->flip) { \
        u = (firstFrame)->right; \
        (sprite)->appearance.bytes.u2 = u; \
        (sprite)->appearance.bytes.u0 = u; \
        u = mapSpriteFrames[(index)].left; \
        (sprite)->appearance.bytes.u3 = u; \
    } else { \
        u = (firstFrame)->left; \
        (sprite)->appearance.bytes.u2 = u; \
        (sprite)->appearance.bytes.u0 = u; \
        u = mapSpriteFrames[(index)].right; \
        (sprite)->appearance.bytes.u3 = u; \
    } \
    (sprite)->appearance.bytes.u1 = u; \
    v = mapSpriteFrames[(index)].top; \
    (sprite)->appearance.bytes.v1 = v; \
    (sprite)->appearance.bytes.v0 = v; \
    v = mapSpriteFrames[(index)].bottom; \
    (sprite)->appearance.bytes.v3 = v; \
    (sprite)->appearance.bytes.v2 = v; \
}

#endif
