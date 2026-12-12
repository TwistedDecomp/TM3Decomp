#include "tracked_sound.h"
#include "entity_spawn_args.h"
#include "rotating_quad.h"
#include "vehicle_health.h"
#include "identity_rotation.h"

extern u8 overlayTintRed, overlayTintGreen, overlayTintBlue;
extern s32 overlayTintIndex;

static inline void setQuadCorner(MapVertex *corner, s32 x, s32 y) {
    corner->x = x;
    corner->y = y;
    corner->z = 0;
}

s32 initializeRotatingQuad(RotatingQuad *quad, void *args) {
    s32 i;
    BattleVehicle *owner;
    const s16 *position;

    quad->owner = NEXT_SPAWN_ARG(args, BattleVehicle *);
    quad->lifetime = NEXT_SPAWN_ARG(args, s32);
    position = NEXT_SPAWN_ARG(args, const s16 *);
    quad->range = NEXT_SPAWN_ARG(args, s32);
    quad->impulseY = NEXT_SPAWN_ARG(args, s32);
    quad->ribbonDamage = NEXT_SPAWN_ARG(args, s32);
    quad->attachedSound = 0;

    owner = quad->owner;
    if (owner) {
        VehicleVitals *vehicle = (VehicleVitals *)owner;
        quad->matrix.transform = vehicle->transform;
        setEffectPosition((EffectPosition *)entityHeaderFromPayload(quad)->position,
                          vehicle->transform.t[0], vehicle->transform.t[1], vehicle->transform.t[2]);
        quad->attachedSound = spawnEntity(ENTITY_TRACKED_SOUND, vehicle->driveSettings->firstSoundSample,
                    SOUND_WITH_OWNER | SOUND_WITH_PITCH, owner, 0x616);
    } else {
        SET_IDENTITY_ROTATION(&quad->matrix);
        setEffectPosition((EffectPosition *)entityHeaderFromPayload(quad)->position,
                          position[0], position[1], position[2]);
        spawnEntity(ENTITY_TRACKED_SOUND, 0x1A, 0);
        overlayTintRed = 255;
        overlayTintGreen = 255;
        overlayTintBlue = 255;
        overlayTintIndex = 1;
    }

    for (i = ROTATING_QUAD_LINKS - 1; i >= 0; i--)
        quad->links[i] = 0;
    setQuadCorner(&quad->corners[0], -80, -80);
    setQuadCorner(&quad->corners[1], 80, -80);
    setQuadCorner(&quad->corners[2], -80, 80);
    setQuadCorner(&quad->corners[3], 80, 80);
    quad->textures = &terrainSpriteFrames->sets[4];
    quad->frame = 0;
    quad->frameTicks = 0;
    quad->links[0] = (RibbonEffect *)spawnEntity(ENTITY_TEXTURED_RIBBON, quad, 0, quad->ribbonDamage);
    quad->linkCount = 1;
    quad->age = 0;
    return 1;
}
