#include "terrain_faces.h"
#include "tim_image.h"
#include "psyq_matrix.h"
#include "map_collision.h"
#include "map_primitive.h"
#include "map_transition.h"
#include "map_effect.h"
#include "map_sprite_appearance.h"
#include "map_settings.h"
#include "tile_map.h"
#include "pickup_entity.h"
#include "entity_spawn.h"
#include "heap_block.h"
#include "navigation_map.h"

s32 *mapPacketOffsets = 0;
MapEffectEntry *mapMaterials = 0;
TileMap *activeTileMap = 0;
u32 D_80089AC4 = 0;
TexturePlacement *terrainTexturePlacements = 0;
MapEntry *mapEntries = 0;
GouraudMapPrimitive *mapGouraudPrimitives = 0;
u32 D_80089AD4 = 0;
MapVertex *mapPacketVertices = 0;
u8 *mapSpawnRecords = 0;
MapSpriteFrame *mapSpriteFrames = 0;
MapSettings *activeMapSettings = 0;
u8 *mapPacketStream = 0;

MapTile *findMapTileAtWorldPosition(s32 x, s32 z) {
    s32 column = (x >> 10) + 32;
    s32 row = (z >> 10) + 32;
    TileMap *map;
    u16 index;

    if ((u32)column < 64 && row >= 0 && row < 64) {
        map = activeTileMap;
        index = map->grid[row][column];
        if (index != 0xFFFF) {
            goto found;
        }
    }
    return 0;

found:
    return &map->tiles[index];
}

MapVertex *findTilePacketVertices(const u8 *packet, const MapTile *tile, s32 groupIndex) {
    const u8 *cursor = mapPacketStream + tile->groups[groupIndex].packetOffset;
    s32 i, packetSize;

    if (packet >= cursor) {
        for (i = 0; i < tile->groups[groupIndex].packetCount; i++) {
            if (cursor == packet) {
                return mapPacketVertices + tile->groups[groupIndex].firstVertex;
            }

            /* The terrain format uses these four textured polygon codes. */
            switch (((const MapPolygon *)cursor)->code) {
            case 0x34:
            case 0x3C:
                packetSize = sizeof(GouraudMapQuad);
                break;
            case 0x24:
            case 0x2C:
                packetSize = sizeof(FlatMapQuad);
                break;
            }
            cursor += packetSize;
        }
    }
    return 0;
}

MapVertex *findMapPacketVertices(const u8 *packet, s32 x, s32 z) {
    s32 xStep = 1, zStep = -1;
    s32 xLength = 1, zLength = 0;
    s32 xCount = 0, zCount;
    s32 movingAlongX = 1;
    s32 searchX = x, searchZ = z;

    do {
        MapTile *tile = findMapTileAtWorldPosition(searchX, searchZ);
        if (tile) {
            MapVertex *vertices = findTilePacketVertices(packet, tile, 0);
            if (vertices) {
                return vertices;
            }
            if (findTilePacketVertices(packet, tile, 1)) {
                return 0;
            }
        }

        if (movingAlongX) {
            if (xCount == xLength) {
                movingAlongX = 0;
                zStep = -zStep;
                zCount = 1;
                zLength++;
            } else {
                xCount++;
            }
        } else if (zCount == zLength) {
            movingAlongX = 1;
            xCount = 1;
            xStep = -xStep;
            xLength++;
        } else {
            zCount++;
        }

        if (movingAlongX) {
            searchX += (u32)xStep * 1024;
        } else {
            searchZ += (u32)zStep * 1024;
        }
    } while (xLength <= 128 && zLength <= 128);
    return 0;
}

void setMapFramePacketsEnabled(MapEntry *entry, s32 state, u8 value) {
    s32 i;
    for (i = 0; i < entry->frames[state].packetCount; i++) {
        u8 *packet = mapPacketStream + mapPacketOffsets[i + entry->frames[state].firstPacket];
        if (((MapPolygon *)packet)->code == 0x3C || ((MapPolygon *)packet)->code == 0x34) {
            ((GouraudMapQuad *)packet)->shading.flags.enabled = value;
        } else {
            ((FlatMapQuad *)packet)->enabled = value;
        }
    }
}

void setCurrentMapFacesEnabled(MapEntry *entry, s16 enabled) {
    s32 i;
    for (i = 0; i < entry->frames[entry->state].collisionFaceCount; i++) {
        mapCollisionTable.faces[i + entry->frames[entry->state].firstCollisionFace].edges[0].attribute.collisionEnabled = enabled;
    }
}

void resetMapEntryStates(void) {
    u32 i;

    for (i = 0; i < activeTileMap->entryCount; i++) {
        MapEntry *entry = &mapEntries[i];
        entry->accumulatedDamage = 0;
        entry->transitionPending = 0;
        entry->linkedPickups = 0;
        if (entry->state) {
            setMapFramePacketsEnabled(entry, entry->state, 0);
            setCurrentMapFacesEnabled(entry, 0);
            entry->state = 0;
            setMapFramePacketsEnabled(entry, 0, 1);
            setCurrentMapFacesEnabled(entry, 1);
        }
    }
}


void drawMapTransition(MapTransition *object, u32 *orderingTable, u8 **packet, u8 *limit, Matrix *view) {
    Matrix transform;
    s32 state = object->state;
    MapEntry *entry = object->entry;
    s32 first = entry->frames[state].firstPrimitive;
    s32 count = entry->frames[state].primitiveCount;
    GouraudMapPrimitive *primitives = mapGouraudPrimitives + first;

    PushMatrix();
    CompMatrix(view, &object->current.transform, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);
    drawGouraudMapPrimitives(primitives, count, orderingTable, packet, limit);
    PopMatrix();
}

static inline void disableMapEntryFrame(MapEntry *entry, EffectPosition *position) {
    s32 state;

    entry->accumulatedDamage = 0;
    state = entry->state;
    if (entry->frames[state].emitFragments) {
        spawnMapEntryFragments(entry, position);
        spawnEntity(ENTITY_DELAYED_CALLBACK, 1, setMapFramePacketsEnabled, 3, entry, entry->state, 0);
    } else {
        setMapFramePacketsEnabled(entry, state, 0);
    }
}

void applyMapEntryDamage(s32 increment, s32 index, EffectPosition *position) {
    MapEntry *entry = &mapEntries[index];
    s32 state;
    PickupEntity **pickup;

    if (entry->state == entry->stateCount - 1 || entry->transitionPending)
        return;
    entry->accumulatedDamage += increment;
    state = entry->state;
    if (entry->accumulatedDamage < entry->frames[state].threshold)
        return;

    disableMapEntryFrame(entry, position);
    setCurrentMapFacesEnabled(entry, 0);
    if (entry->frames[entry->state].deferred) {
        spawnEntity(ENTITY_MAP_TRANSITION, entry);
        entry->transitionPending = 1;
    }
    entry->state++;
    if (!entry->frames[entry->state - 1].deferred)
        setMapFramePacketsEnabled(entry, entry->state, 1);
    setCurrentMapFacesEnabled(entry, 1);
    applyNavigationBindingState(entry->navigationBindingIndex, entry->state);

    if (entry->linkedPickups && entry->state >= entry->stateCount - 1) {
        pickup = entry->linkedPickups;
        while (*pickup) {
            (*pickup)->pickup.state = PICKUP_AVAILABLE;
            pickup++;
        }
        freeHeapBlock(entry->linkedPickups);
        entry->linkedPickups = 0;
    }
    spawnBurstParticle(position, 0, 500, 0, 0, BURST_DEFAULT_VOLUME);
}

void spawnMapEntities(void) {
    u32 i;
    MapSpawn *spawn;

    resetMapEntryStates();
    spawn = (MapSpawn *)mapSpawnRecords;
    for (i = 0; i < activeTileMap->spawnCount; i++) {
        spawnEntity(spawn->kind, spawn);
        spawn = (MapSpawn *)((u8 *)spawn + spawn->size);
    }
}
