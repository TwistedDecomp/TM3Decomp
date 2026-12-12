#include "scaled_position.h"
#include "entity_spawn_args.h"
#include "bullet_flight.h"

extern BulletNamePrefix unknownBulletSource[];
extern char bulletWeaponLabel[];
extern const char projectilePlayerFormat[];
extern const char *vehicleRosterNames[];
extern s32 formatGameText(char *dst, const char *format, ...);
extern s8 *PsyqStrcpy(s8 *dst, s8 *src);

s32 initializeBullet(BulletFlight *shot, char *arguments) {
    VehicleVitals *source;
    EffectPosition *origin, *direction;
    s32 speed;
    s32 velocity[3];
    const s32 *motion;

    source = NEXT_SPAWN_ARG(arguments, VehicleVitals *);
    shot->source = source;
    if (entityHeaderFromPayload(source)->kind != ENTITY_VEHICLE)
        shot->sourceName.prefix = unknownBulletSource[0];
    else if (source->mode == 1)
        formatGameText(shot->sourceName.text, projectilePlayerFormat, source->viewport + 1);
    else
        PsyqStrcpy((s8 *)shot->sourceName.text, (s8 *)vehicleRosterNames[source->character]);

    shot->weaponName = bulletWeaponLabel;
    origin = NEXT_SPAWN_ARG(arguments, EffectPosition *);
    setEffectPosition(&shot->end, origin->x, origin->y, origin->z);
    {
        EffectPosition *end = &shot->end;
        setEffectPosition(&shot->start, end->x, end->y, end->z);
    }
    direction = NEXT_SPAWN_ARG(arguments, EffectPosition *);
    speed = NEXT_SPAWN_ARG(arguments, s32);
    gteScaleVec16To32Q12(velocity, speed, &direction->x);
    motion = velocity;
    setEffectPosition(&shot->velocity, motion[0], motion[1], motion[2]);
    shot->terrainHit = 0;
    shot->hitVehicle = 0;
    shot->stopAtTerrain = 1;
    return 1;
}
