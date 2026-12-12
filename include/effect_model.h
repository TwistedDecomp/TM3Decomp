#ifndef TM3_EFFECT_MODEL_H
#define TM3_EFFECT_MODEL_H

#include "terrain_geometry.h"
#include "terrain_frames.h"

typedef struct {
    u8 intensity, doubleSided, field02, command;
    u8 vertices[4];
    TerrainFrame textures;
} EffectModelFace;

typedef struct {
    TerrainModel models[9];
    TerrainFrameSet sets[8];
    u32 faceCount, vertexCount;
    EffectModelFace *faces;
    MapVertex *vertices;
    u8 *data;
} TerrainRenderData;

extern TerrainRenderData *terrainRenderData;

s32 drawEffectModelTextured(const TerrainModel *model, const EffectModelFace *faces, const MapVertex *vertices,
                  s32 frame, u32 *table, u8 **cursor, u8 *limit);
s32 drawEffectModelTinted(const TerrainModel *model, const EffectModelFace *faces, const MapVertex *vertices,
                  s32 frame, u32 color, u32 *table, u8 **cursor, u8 *limit);

#endif
