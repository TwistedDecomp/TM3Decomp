#include "psyq_matrix.h"
#include "game_random.h"
#include "entity_spawn.h"
#include "battle_vehicle.h"
#include "owner_effect_transform.h"

static inline void averageWeaponContactVelocity(TransformVector *out, const VehicleVitals *owner) {
    out->x = (owner->contacts[7].velocity[0] + owner->contacts[6].velocity[0]) / 2;
    out->y = (owner->contacts[7].velocity[1] + owner->contacts[6].velocity[1]) / 2;
    out->z = (owner->contacts[7].velocity[2] + owner->contacts[6].velocity[2]) / 2;
}

s32 updateJitteredEffectTransform(FlameEmitter *effect) {
    VehicleVitals *owner = (VehicleVitals *)effect->owner;
    struct { EffectPosition coords; s16 pad; } local;
    EffectPosition *axis;
    TransformVector average;
    TransformVector *vector;
    PartList *model;
    ModelVertex *point;
    s32 scale, x, y, z;

    if (isBattleVehicleRegistered(owner)) {
        axis = &local.coords;
        readOwnerAxis(&effect->axis, owner);
        model = owner->model.lists[CAR_DETAIL_HIGH];
        point = &model->weaponMounts[WEAPON_MOUNT_CENTER];
        setEffectPosition(axis, point->x, point->y, point->z);
        local.coords.z += (nextGameRandom() & 15) - 8;
        ApplyMatrixSV(&owner->transform, (const TransformAxis *)axis, (TransformAxis *)&effect->position);
        effect->position.x += (s16)owner->transform.t[0];
        effect->position.y += (s16)owner->transform.t[1];
        effect->position.z += (s16)owner->transform.t[2];
        readOwnerAxis(axis, owner);
        vector = &average;
        averageWeaponContactVelocity(&average, owner);
        scale = dotVec32By16(&vector->x, &axis->x);
        gteScaleVec16To32Q12(&vector->x, ((scale + 0x800) >> 12) + 2400, &axis->x);
        x = average.x;
        y = vector->y;
        z = vector->z;
        setEffectPosition(&effect->projected, x, y, z);
        return 1;
    }
    return 0;
}
