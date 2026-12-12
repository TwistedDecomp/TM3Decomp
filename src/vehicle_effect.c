#include "vehicle_health.h"
#include "sprite_effect.h"
#include "entity_dispatch.h"
#include "entity_storage.h"
#include "actor_update.h"
#include "effect_spawn_callbacks.h"


s32 refreshVehicleEffect(u8 *owner, u8 *other) {
    VehicleVitals *vehicle = (VehicleVitals *)owner;
    SpriteEffect *current = (SpriteEffect *)vehicle->burnEffect;
    EffectPosition point;
    SpriteEffectParameters spawn;
    s16 *origin;

    vehicle->burnActive = 1;
    if (current) {
        if (current == (SpriteEffect *)other) {
            return 0;
        }
        other = (u8 *)current;
        ((SpriteEffect *)other)->ticks = 0;
        ((SpriteEffect *)other)->elapsed = 0;
        scheduleActorTurbo((ActorUpdate *)owner);
        return 1;
    }
    origin = entityHeaderFromPayload(owner)->position;
    setEffectPosition(&point, origin[0], origin[1], origin[2]);
    spawn.kind = ENTITY_SPRITE_EFFECT;
    spawn.field1 = 0;
    spawn.size = 128;
    spawn.position.x = point.x;
    spawn.position.y = point.y;
    spawn.position.z = point.z;
    spawn.recordSize = sizeof(spawn);
    spawn.sequence = 3;
    spawn.duration = 4;
    spawn.width = 120;
    spawn.height = 120;
    spawn.flags = 0;
    vehicle->burnEffect = spawnEntity(ENTITY_SPRITE_EFFECT, &spawn);
    return 1;
}
