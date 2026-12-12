#ifndef TM3_TERRAIN_FRAMES_H
#define TM3_TERRAIN_FRAMES_H

#include "textured_quad.h"

typedef union {
    u32 offset;
    const QuadTexture *texture;
} TerrainFrame;

typedef struct {
    s16 count;
    s16 width, height;
    u8 reserved06[2];
    TerrainFrame frames[24];
} TerrainFrameSet;

typedef struct {
    TerrainFrameSet sets[6];
    u8 *data;
} TerrainSpriteFrames;

extern TerrainFrameSet *terrainEffectFrameSets;
extern TerrainSpriteFrames *terrainSpriteFrames;

#endif
