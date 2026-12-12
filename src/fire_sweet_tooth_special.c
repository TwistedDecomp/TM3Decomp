#include "vehicle_projectile.h"
#include "vehicle_special_sound.h"
#include "vehicle_weapons.h"

struct Entity *fireSweetToothSpecial(u8 *entity, s32 kind) {
    s16 position[4];
    struct Entity *spawned;
    s32 targetType;
    Matrix transform;
    struct BattleVehicle *target;
    struct Entity *result;
    const PartList *list;
    s32 entryCount;
    s32 i;

    if (((VehicleArsenal *)entity)->slots[WEAPON_SLOT_SPECIAL].active != 0) {
        resolveProjectileImpact(((VehicleArsenal *)entity)->slots[WEAPON_SLOT_SPECIAL].active);
        ((VehicleArsenal *)entity)->slots[WEAPON_SLOT_SPECIAL].active = 0;
    } else {
        target = prepareWeaponAimTarget(kind, entity, &transform);
        getVehicleWeaponMountPosition(entity, WEAPON_MOUNT_CENTER, position);
        result = spawnEntity(ENTITY_PROJECTILE, 0xF, 0x10, entity, target, position, &transform, kind);
        i = 0;
        if (result != 0) {
            ((VehicleEffect *)result)->partIndex = 0;
            list = ((VehicleVitals *)entity)->model.lists[CAR_DETAIL_HIGH];
            entryCount = list->count;
            if (entryCount > 0) {
                s32 count;
                spawned = result;
                targetType = 4;
                count = entryCount;
                do {
                    if (list->parts[i].kind == targetType) {
                        ((VehicleEffect *)spawned)->partIndex = i;
                        goto store_result;
                    }
                    i += 1;
                } while (i < count);
            }

        store_result:
            ((VehicleArsenal *)entity)->slots[WEAPON_SLOT_SPECIAL].active = result;
        }
    }
    spawnVehicleSpecialSound((VehicleVitals *)entity, 0x4B0);
    return ((VehicleArsenal *)entity)->slots[WEAPON_SLOT_SPECIAL].active;
}
