#ifndef TM3_VEHICLE_WEAPONS_H
#define TM3_VEHICLE_WEAPONS_H

#include "vehicle_controls.h"
#include "weapon_slot.h"

typedef struct {
    u8 reserved00[0xD00];
    s8 mode;
    u8 reservedD01[0xF54 - 0xD01];
    s32 player, variant;
    VehicleControl controls;
    u8 reservedFC8[0x1008 - 0xFC8];
    s16 specialRegenTimer, specialRegenInterval;
    u8 reserved100C[12];
    WeaponSlot slots[WEAPON_SLOT_COUNT];
} VehicleArsenal;

extern WeaponHandler vehicleSpecialHandlers[16];

void spawnVehicleEffects(u8 *owner);
void spawnGroundVortexSpecial(u8 *owner);
void fireFlameStreamSpecial(u8 *owner);
void spawnElectricArcSpecial(u8 *owner);
void fireSonicWaveSpecial(u8 *owner);
void fireSpinningHomingSpecial(u8 *owner, s32 mode);
void fireHeavyBoltSpecial(u8 *owner, s32 mode);
void accelerateVehicleContacts(u8 *owner, s32 mode);
void fireArcingBlastSpecial(u8 *owner, s32 mode);
void fireTriColorSpecial(u8 *owner, s32 mode);
void fireFreezeFlameSpecial(u8 *owner, s32 mode);
WeaponAction fireQuadVolleySpecial, fireGhostMissileSpecial, fireTripleSpreadSpecial;

void selectWeaponSlotIfEmpty(VehicleArsenal *arsenal, s32 slot);
void consumeWeaponAmmo(VehicleArsenal *arsenal, s32 index);
void stepSelectedWeaponSlot(VehicleArsenal *arsenal, s32 direction);
void cycleSelectedWeapon(VehicleArsenal *arsenal, s32 direction);
s32 isDetonableWeaponSelected(VehicleArsenal *arsenal);
s32 hasActiveDetonableWeapon(VehicleArsenal *arsenal);
void updateSpecialWeaponRegen(VehicleArsenal *arsenal);
void initializeVehicleWeapons(VehicleArsenal *entity);
void fireSelectedWeapon(VehicleArsenal *entity, s32 kind);

#endif
