#include "gte_vector.h"
#include "game_random.h"
#include "entity_spawn.h"
#include "gte_square.h"
#include "tile_map.h"

/* Packet offset table and packet data. The strong definitions are in tile_map.c. */
s32 *mapPacketOffsets;
u8 *mapPacketStream;

static inline void setVector(GteVector *vector, s32 x, s32 y, s32 z) {
    vector->component[0] = x;
    vector->component[1] = y;
    vector->component[2] = z;
}

/*
 * Spawn one type-14 entity for each packet of the entry's current frame that
 * has vertices near the origin. Each flies away from the origin along the line
 * to its polygon's centroid, never downward, at a random speed.
 */
void spawnMapEntryFragments(MapEntry *entry, const EffectPosition *origin) {
    GteVector velocity;
    TransformVector center;
    s32 i;

    for (i = 0; i < entry->frames[entry->state].packetCount; i++) {
        TransformVector *centroid = &center;
        u8 *packet = mapPacketStream + mapPacketOffsets[i + entry->frames[entry->state].firstPacket];
        MapVertex *vertices = findMapPacketVertices(packet, origin->x, origin->z);

        if (vertices) {
            getMapPolygonCentroid((const MapPolygon *)packet, vertices, centroid);
            {
                /* Read both points completely before storing the difference. */
                s32 x = centroid->x, y = centroid->y, z = centroid->z;
                s32 originX = origin->x, originY = origin->y, originZ = origin->z;

                x = (u32)x - originX;
                y = (u32)y - originY;
                z = (u32)z - originZ;
                setVector(&velocity, x, y, z);
            }
            if (velocity.component[1] > 0)
                velocity.component[1] = -velocity.component[1];
            velocity.component[1] <<= 3;
            gteNormalizeVec32To32(velocity.component, velocity.component);
            setVector(&velocity, velocity.component[0] * (nextGameRandom() % 1536 + 768),
                      velocity.component[1] * (nextGameRandom() % 1536 + 768),
                      velocity.component[2] * (nextGameRandom() % 1536 + 768));
            spawnEntity(ENTITY_POLYGON_DEBRIS, packet, vertices, centroid, &velocity);
        }
    }
}
