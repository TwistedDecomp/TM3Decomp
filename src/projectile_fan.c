#include "vehicle_weapons.h"
#include "vehicle_effect_trail.h"
#include "battle_vehicle.h"
#include "owner_effect_transform.h"

extern s32 rcos(s32 angle);
extern s32 rsin(s32 angle);

static inline void setVector(s32 *out, s32 x, s32 y, s32 z) {
    out[0] = x;
    out[1] = y;
    out[2] = z;
}

void spawnProjectileFan(VehicleEffect *effect) {
    EffectPosition direction, axis;
    s32 base[3], offset[3];
    s32 angleStep = 4096 / 6;
    s32 angle = angleStep;
    s32 projection, i;
    u8 *owner;
    s32 *projected, *radial;
    EffectPosition *output, *forward;
    EffectPosition *flight = &effect->direction;

    projected = base;
    forward = &axis;
    setEffectPosition(forward, effect->transform.m[2], effect->transform.m[5], effect->transform.m[8]);
    setVector(projected, flight->x, flight->y, flight->z);
    projection = dotVec32By16(projected, &forward->x);
    gteScaleVec16To32Q12(projected, projection / 8, &forward->x);

    for (i = 0; i < 6; angle += angleStep, i++) {
        offset[0] = (rcos(angle) * 768 + 0x800) >> 12;
        offset[1] = -0x600;
        offset[2] = (rsin(angle) * 768 + 0x800) >> 12;
        output = &direction;
        radial = offset;
        {
            s32 x = radial[0], y = radial[1], z = radial[2];
            s32 px = base[0], py = projected[1], pz = projected[2];
            x += (u32)px;
            y += (u32)py;
            z += (u32)pz;
            direction.x = x;
            output->y = y;
            output->z = z;
        }
        spawnEntity(ENTITY_MOVING_EFFECT, &effect->current, output);
    }

    owner = effect->owner;
    if (isBattleVehicleRegistered(owner))
        consumeWeaponAmmo((VehicleArsenal *)owner, effect->ownerSlot);
}
