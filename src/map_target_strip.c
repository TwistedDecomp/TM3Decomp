#include "gte_vector.h"
#include "tile_map.h"
#include "effect_position.h"
#include "grid_entity.h"
#include "weapon_slot.h"
#include "entity_spawn.h"

/*
 * Strip settings. The strong definitions and their initial zeroes are in
 * entity_render.c, whose functions surround this one in the executable.
 */
s32 mapStripDurationQ12, mapStripSpeed, mapStripImpactImpulse, mapStripDamage;

/*
 * Launch a strip (entity type 20) from the first kind-2 map target, facing
 * along the radar grid entity's third rotation column.
 *
 * The scan stops at an empty entry, at a kind-2 entry, or after 128 entries.
 * Index 128 is one past the table and reads the reserved bytes that follow it.
 */
struct Entity *fireRadarBeam(u8 *owner, s32 kind) {
    EffectPosition position, direction;
    s32 column[3];
    Matrix transform;
    GridEntity *grid;
    struct Entity *strip = 0;
    s32 index = 0;
    u8 *stripOwner = owner;

    while (activeTileMap->spawnPoints[index].kind != 0 &&
           activeTileMap->spawnPoints[index].kind != 2 && index < 128)
        index++;

    if (activeTileMap->spawnPoints[index].kind == 2 && index < 128) {
        grid = getRadarGridEntity();
        if (grid) {
            const Matrix *source = &grid->matrix.transform;
            s32 *axis;
            s32 x, y, z;
            s32 lifetime;

            setEffectPosition(&position, activeTileMap->spawnPoints[index].position.x,
                              activeTileMap->spawnPoints[index].position.y,
                              activeTileMap->spawnPoints[index].position.z);
            axis = column;
            x = source->m[2];
            y = source->m[5];
            z = source->m[8];
            axis[0] = x;
            axis[1] = y;
            axis[2] = z;
            gteNormalizeVec32To16(axis, &direction.x);

            transform.m[2] = direction.x;
            transform.m[5] = direction.y;
            transform.m[8] = direction.z;
            transform.m[0] = direction.z;
            transform.m[3] = 0;
            transform.m[6] = -direction.x;
            orthonormalizeRotationColumns(&transform, 2, 0);

            lifetime = ((u32)mapStripDurationQ12 * 30 + 0x800) >> 12;
            strip = spawnEntity(ENTITY_MAP_STRIP, stripOwner, &transform, &position, mapStripSpeed,
                                  lifetime, mapStripDamage, mapStripImpactImpulse);
        }
    }
    return strip;
}
