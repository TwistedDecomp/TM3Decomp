#include "entity_spawn.h"
#include "battle_vehicle.h"
#include "owner_effect_transform.h"

s32 updateOwnerEffectTransform(struct OwnerEffect *effect) {
    VehicleVitals *owner = (VehicleVitals *)effect->owner;
    TransformVector average;
    EffectPosition *axis = &effect->axis;
    TransformVector *src;
    OwnerMatrixHalf *matrix;
    s32 x, y, z, scale;

    if (isBattleVehicleRegistered(owner)) {
        matrix = (OwnerMatrixHalf *)(&owner->transform);
        effect->matrix.halves[0] = matrix[0];
        effect->matrix.halves[1] = matrix[1];
        getVehicleWeaponMountPosition((u8 *)owner, WEAPON_MOUNT_CENTER, &effect->position);
        readOwnerAxis(axis, owner);
        average.x = (owner->contacts[7].velocity[0] + owner->contacts[6].velocity[0]) / 2;
        average.y = (owner->contacts[7].velocity[1] + owner->contacts[6].velocity[1]) / 2;
        average.z = (owner->contacts[7].velocity[2] + owner->contacts[6].velocity[2]) / 2;
        scale = dotVec32By16(&average.x, &axis->x);
        gteScaleVec16To32Q12(&average.x, ((scale + 0x800) >> 12) + 4000, &axis->x);

        src = &average;
        x = average.x;
        y = src->y;
        z = src->z;
        setEffectPosition(&effect->projected, x, y, z);
        return 1;
    }
    return 0;
}
