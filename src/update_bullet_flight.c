#include "entity_spawn.h"
#include "map_effect.h"
#include "bullet_flight.h"

void updateBulletFlight(BulletFlight *shot) {
    s32 index;

    if (advanceBulletFlight(shot, (struct Entity *)shot, 0x14, 0xA)) {
        return;
    }
    index = shot->terrain.material;
    spawnBurstParticle(&shot->end, 2, 0x3C, mapMaterials[index].surfaceKind, 0, BURST_DEFAULT_VOLUME);
    requestEntityRemoval(shot);
}
