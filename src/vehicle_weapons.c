#include "cheat_codes.h"
#include "projectile_tuning.h"
#include "vehicle_weapons.h"
#include "vehicle_projectile.h"
#include "weapon_runtime_tables.h"

void initializeVehicleWeapons(VehicleArsenal *entity) {
    s32 index, variant;
    WeaponHandler handler;

    for (index = 0; index < WEAPON_SLOT_SPECIAL; index++) {
        if (entity->mode == 1) {
            if (index != WEAPON_SLOT_FREEZE && index < WEAPON_SLOT_RADAR && isCheatEnabled(CHEAT_UNLIMITED_AMMO)) {
                entity->slots[index].ammo = 99;
            } else {
                entity->slots[index].ammo = weaponDefinitions[index].startingAmmo;
            }
        } else {
            entity->slots[index].ammo = -1;
        }
        entity->slots[index].entityKind = weaponDefinitions[index].entityKind;
        entity->slots[index].variant = weaponDefinitions[index].variant;
        entity->slots[index].cooldown = 0;
        entity->slots[index].active = 0;
        entity->slots[index].handler = (WeaponHandler)weaponDefinitions[index].handler;
    }

    /* The final slot uses the vehicle-specific ammo and handler tables. */
    for (index = WEAPON_SLOT_SPECIAL; index < WEAPON_SLOT_COUNT; index++) {
        if (entity->mode == 1) {
            variant = entity->variant;
            entity->slots[index].ammo = (u16)vehicleSpecialStartingAmmo[variant];
        } else {
            entity->slots[index].ammo = -1;
        }
        entity->slots[index].active = 0;
        handler = vehicleSpecialHandlers[entity->variant];
        entity->slots[index].variant = 0;
        entity->slots[index].cooldown = 0;
        entity->slots[index].handler = handler;
    }

    variant = entity->variant;
    entity->specialRegenInterval = ((u32)vehicleSpecialRegenIntervals[variant] * 30 + 0x800) >> 12;
    entity->specialRegenTimer = 0;
    if (isCheatEnabled(CHEAT_FULL_TURN_STRENGTH)) {
        for (index = 23; index >= 0; index--) {
            projectileFullTurnStrength[index] = 1;
        }
    }
    if (isCheatEnabled(CHEAT_FAST_SPECIAL_REGEN)) {
        for (index = 15; index >= 0; index--) {
            vehicleSpecialRegenIntervals[index] = 0x1000;
        }
    }
    if (isCheatEnabled(CHEAT_HOMING_RAIN)) {
        projectileDefinitions[7].update = updateHomingProjectile;
        projectileTurnLimit[7] = projectileTurnLimit[1];
    }
    if (isCheatEnabled(CHEAT_FREEZE_AMMO)) {
        entity->slots[WEAPON_SLOT_FREEZE].ammo = 99;
    }
}
