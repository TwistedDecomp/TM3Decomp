#ifndef TILE_MAP_H
#define TILE_MAP_H

#include "transform_basis.h"
#include "entity_spawn.h"
#include "effect_position.h"

typedef struct {
    u8 vertexCount;
    u8 packetCount;
    u16 firstVertex;
    u32 packetOffset;
} MapPacketGroup;

struct EntityHeader;

typedef struct MapTile {
    s16 rows[4];
    u8 reserved08, collisionFaceCount;
    u16 firstCollisionIndex;
    struct EntityHeader *drawHead, *collisionHead;
    struct MapTile *nextCollisionCell;
    struct MapTile *neighbors[4];
    MapPacketGroup groups[2];
} MapTile;

typedef TransformAxis MapVertex;

/* Common prefix of the variable-length placed entity records in the TER. */
typedef struct {
    u8 kind, reserved01[3];
    EffectPosition position;
    u16 size;
} MapSpawn;

typedef struct {
    EffectPosition position;
    u8 kind, entry;
} MapSpawnPoint;

typedef struct {
    TransformAxis position, direction;
} VehicleSpawnPoint;

typedef struct TileMap {
    u16 grid[64][64];
    VehicleSpawnPoint vehicleSpawns[64];
    MapSpawnPoint spawnPoints[128];
    u8 reserved2800[0x10];
    u16 tileCount, packetCount;
    u32 vertexCount;
    u16 collisionIndexCount, collisionFaceCount;
    u16 objectCount, materialCount;
    u32 spawnCount;
    u32 spawnTableBytes;
    u32 entryCount;
    u32 packetOffsetCount;
    u16 textureAnimationCount, textureAnimationTableBytes;
    u32 texturePixelBytes;
    u32 gouraudPrimitiveCount;
    MapTile tiles[0];
} TileMap;

typedef struct {
    u8 color[3], code, vertex[4];
} MapPolygon;

MapVertex *findTilePacketVertices(const u8 *packet, const MapTile *tile, s32 groupIndex);

MapVertex *findMapPacketVertices(const u8 *packet, s32 x, s32 z);

s32 getMapPolygonVertexIndices(const MapPolygon *polygon, s32 *first, s32 *second,
                               s32 *third, s32 *fourth);

void getMapPolygonCentroid(const MapPolygon *polygon, const MapVertex *vertices,
                           TransformVector *center);

typedef struct {
    s16 threshold;
    u8 reserved02[2];
    u8 emitFragments, reserved05[3];
    u8 deferred, reserved09, primitiveCount, emissionRate;
    u16 firstPrimitive, startDelay;
    MapVertex origin;
    Matrix target;
    s32 firstPacket, packetCount;
    s32 firstCollisionFace, collisionFaceCount;
} MapFrame;

typedef struct {
    u8 stateCount;
    u8 state;
    u8 transitionPending;
    u8 reserved3;
    s16 accumulatedDamage;
    s16 navigationBindingIndex;
    MapFrame frames[4];
    struct PickupEntity **linkedPickups;
    char name[16];
} MapEntry;

extern TileMap *activeTileMap;
s32 sampleMapShade(s32 x, s32 z);

MapTile *findEntityMapTile(struct EntityHeader *entity);


void setMapFramePacketsEnabled(MapEntry *entry, s32 state, u8 enabled);
void applyMapEntryDamage(s32 increment, s32 index, EffectPosition *position);
void spawnMapEntryFragments(MapEntry *entry, const EffectPosition *origin);

#endif
