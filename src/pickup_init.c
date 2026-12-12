#include "menu_battle_settings.h"
#include "game_random.h"
#include "cheat_codes.h"
#include "entity_storage.h"
#include "heap_block.h"
#include "map_settings.h"
#include "pickup_navigation.h"
#include "identity_rotation.h"

TerrainGeometry *terrainGeometry;

extern MapEntry *mapEntries;
extern s16 pickupCandidateKinds[];

#define IS_HEALTH_PICKUP(kind) ((kind) == PICKUP_HEALTH || (kind) == PICKUP_HEALTH_15)

static inline void attachPickup(PickupEntity *item) {
    PickupEntity **pickups, **replacement;
    PickupEntity **out, **src;
    s32 count;

    if (item->spawn->entryIndex >= 0) {
        pickups = mapEntries[item->spawn->entryIndex].linkedPickups;
        for (count = 0; pickups && pickups[count]; count++)
            ;
        replacement = allocateHeapBlock((count + 2) * sizeof(*replacement));
        if (!replacement)
            return;

        out = replacement;
        for (src = pickups; pickups && *src; src++)
            *out++ = *src;
        *out++ = item;
        *out = 0;
        if (pickups)
            freeHeapBlock(pickups);
        mapEntries[item->spawn->entryIndex].linkedPickups = replacement;
        item->pickup.state = PICKUP_HIDDEN;
    } else {
        item->pickup.state = PICKUP_AVAILABLE;
    }
}

s32 initializePickup(struct Entity *entity, void *arguments) {
    PickupEntity *item = (PickupEntity *)entity;
    PickupSpawn *spawn;
    EntityHeader *header;
    s32 duration;

    item->spawn = *(PickupSpawn **)arguments;
    spawn = item->spawn;
    item->pickup.kind = spawn->kind;
    item->respawnTime = item->spawn->respawnFactor;
    if (isCheatEnabled(CHEAT_NO_PICKUPS))
        return 0;

    if (item->respawnTime != PICKUP_NO_RESPAWN) {
        if (IS_HEALTH_PICKUP(item->pickup.kind)) {
            item->respawnTime = 0;
        } else {
            duration = activeMapSettings->weaponRespawn * item->respawnTime;
            item->respawnTime = pickupRespawnTicks(duration);
        }
    }
    if (!IS_HEALTH_PICKUP(item->pickup.kind)) {
        s32 count = 0;
        if (isCheatEnabled(CHEAT_NAPALM_PICKUPS))
            pickupCandidateKinds[count++] = 6;
        if (isCheatEnabled(CHEAT_POWER_PICKUPS))
            pickupCandidateKinds[count++] = 2;
        if (isCheatEnabled(CHEAT_HOMING_PICKUPS))
            pickupCandidateKinds[count++] = 3;
        if (isCheatEnabled(CHEAT_REMOTE_PICKUPS))
            pickupCandidateKinds[count++] = 7;
        if (count)
            item->pickup.kind = pickupCandidateKinds[nextGameRandom() % count];
    } else {
        if (isCheatEnabled(CHEAT_NO_HEALTH_PICKUPS))
            return 0;
        if (isCheatEnabled(CHEAT_ELIMINATION_HEALTH_DELAY) && menuBattleSettings.eliminationMode == 1)
            item->respawnTime = PICKUP_NO_RESPAWN;
    }

    attachPickup(item);
    item->pickup.timer = 0;
    {
        s32 difference = 1 - item->spawn->amount;
        item->pickup.amount = 1 - (difference & (difference >> 31));
    }
    SET_IDENTITY_ROTATION(&item->matrix);
    item->angle = nextGameRandom() % 1024;
    header = entityHeaderFromPayload(item);
    setEffectPosition((EffectPosition *)header->position,
                      item->spawn->placement.position.x,
                      item->spawn->placement.position.y,
                      item->spawn->placement.position.z);
    item->matrix.transform.t[0] = item->spawn->placement.position.x;
    item->matrix.transform.t[1] = item->spawn->placement.position.y;
    item->matrix.transform.t[2] = item->spawn->placement.position.z;
    header->collisionRadius = 40;
    item->model = &terrainGeometry->models[item->pickup.kind];
    if (IS_HEALTH_PICKUP(item->pickup.kind) && !isCheatEnabled(CHEAT_OMIT_HEALTH_NAVIGATION))
        registerNavigationPickup(item);
    return 1;
}
