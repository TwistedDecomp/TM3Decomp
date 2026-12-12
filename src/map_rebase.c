#include "map_collision.h"
#include "map_effect.h"
#include "terrain_faces.h"
#include "grid_entity.h"
#include "textured_quad_effect.h"

#ifndef NULL
#define NULL 0
#endif

typedef struct { s8 column, row; } TileOffset;

s32 *mapPacketOffsets;
MapEffectEntry *mapMaterials;
TileMap *activeTileMap;
MapEntry *mapEntries;
GouraudMapPrimitive *mapGouraudPrimitives;
MapVertex *mapPacketVertices;
u8 *mapSpawnRecords;
u8 *mapPacketStream;
extern u32 *textureAnimationOffsets;
extern u32 texturePixelBaseAddress;

typedef struct { u8 bytes[0xC0]; } ScratchObjects;

static inline u32 resolveMapOffset(u32 v, u8 *objects) {
    if ((v & 0x1F800000) != 0x1F800000) {
        return v + (u32)activeTileMap;
    }
    return (u32)(objects + ((v - 0x1F800340u) / 24) * 24);
}

static inline void linkTileNeighbors(void) {
    s32 row, column;
    for (row = 0; row < 64; row++) {
        for (column = 0; column < 64; column++) {
            TileOffset offset[4] = {{1, -1}, {1, 0}, {1, 1}, {0, 1}};
            u16 index = activeTileMap->grid[row][column];
            if (index != 0xFFFF) {
                MapTile *tile = &activeTileMap->tiles[index];
                s32 direction;
                for (direction = 0; direction < 4; direction++) {
                    s32 r = row + offset[direction].row;
                    s32 c = column + offset[direction].column;
                    if ((u32)c < 64 && r >= 0 && r < 64) {
                        u16 adjacent = activeTileMap->grid[r][c];
                        if (adjacent != 0xFFFF) {
                            tile->neighbors[direction] = &activeTileMap->tiles[adjacent];
                            continue;
                        }
                    }
                    tile->neighbors[direction] = NULL;
                }
            }
        }
    }
}

void rebaseTileMap(TileMap *map) {
    u8 *objects;
    u8 *p;
    u32 i;
    s32 j;
    GouraudMapPrimitive *g;

    activeTileMap = map;
    objects = (u8 *)(map->tiles + map->tileCount);

    /* The first eight 24-byte objects occupy the scratchpad copy. */
    *(ScratchObjects *)0x1F800340 = *(ScratchObjects *)objects;

    /* Variable-length spawn records follow the fixed-size map objects. */
    mapSpawnRecords = objects + (activeTileMap->objectCount * 0x18);
    p = mapSpawnRecords;
    for (i = 0; i < activeTileMap->spawnCount; i++) {
        if (((MapSpawn *)p)->kind == ENTITY_TEXTURED_QUAD) {
            TexturedQuadPlacement *quad = (TexturedQuadPlacement *)p;
            u32 address = (u32)quad->texture;
            if ((address & 0x1F800000) != 0x1F800000) {
                quad->texture = (const QuadTexture *)(address + (u32)activeTileMap);
            } else {
                quad->texture = (const QuadTexture *)(objects + ((address - 0x1F800340u) / 24) * 24);
            }
        } else if (((MapSpawn *)p)->kind == ENTITY_GRID_ENTITY) {
            GridEntityConfig *config = (GridEntityConfig *)p;
            s32 k;
            for (k = 0; k < config->primitiveCount; k++) {
                config->primitives[k].texture = (const QuadTexture *)resolveMapOffset(
                    (u32)config->primitives[k].texture, objects);
            }
        }
        p += ((MapSpawn *)p)->size;
    }

    p = mapSpawnRecords + activeTileMap->spawnTableBytes;
    mapPacketOffsets = (s32 *)p;
    mapEntries = (MapEntry *)(mapPacketOffsets + activeTileMap->packetOffsetCount);
    p = (u8 *)(mapEntries + activeTileMap->entryCount);
    mapCollisionTable.indices = (s16 *)p;
    mapCollisionTable.indexCount = activeTileMap->collisionIndexCount;
    mapCollisionTable.faces = (MapCollisionFace *)(mapCollisionTable.indices + mapCollisionTable.indexCount);
    mapCollisionTable.faceCount = activeTileMap->collisionFaceCount;
    p = (u8 *)(mapCollisionTable.faces + mapCollisionTable.faceCount);
    textureAnimationOffsets = (u32 *)p;
    texturePixelBaseAddress = (u32)(p + activeTileMap->textureAnimationTableBytes);
    mapMaterials = (MapEffectEntry *)((u8 *)texturePixelBaseAddress + activeTileMap->texturePixelBytes);
    mapPacketStream = (u8 *)(mapMaterials + activeTileMap->materialCount);
    p = mapPacketStream;

    for (j = 0; j < activeTileMap->packetCount; j++) {
        u8 op = ((MapPolygon *)p)->code;
        switch (op) {
        case 0x24:
        case 0x2C:
            ((FlatMapQuad *)p)->texture = (const TerrainFaceTexture *)resolveMapOffset(
                (u32)((FlatMapQuad *)p)->texture, objects);
            p += sizeof(FlatMapQuad);
            break;
        case 0x34:
        case 0x3C:
            ((GouraudMapQuad *)p)->texture = (const TerrainFaceTexture *)resolveMapOffset(
                (u32)((GouraudMapQuad *)p)->texture, objects);
            p += sizeof(GouraudMapQuad);
            break;
        }
    }
    mapPacketVertices = (MapVertex *)p;

    mapGouraudPrimitives = (GouraudMapPrimitive *)(p + activeTileMap->vertexCount * sizeof(MapVertex));
    g = mapGouraudPrimitives;
    for (i = 0; i < activeTileMap->gouraudPrimitiveCount; i++) {
        g->texture = (const QuadTexture *)resolveMapOffset((u32)g->texture, objects);
        g++;
    }

    linkTileNeighbors();
}
