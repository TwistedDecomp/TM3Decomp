/*
 * Weapon slot definitions table (`weaponDefinitions` at 0x8007E0F8..0x8007E238,
 * 320 B = 16 entries x 20 B `WeaponDefinition`).
 *
 * Consumer & bounds evidence:
 *   - Read by initializeVehicleWeapons (src/vehicle_weapons.c:19-28) for slots 0..14
 *     (slot 15's ammo, variant, and handler are overridden from the per-vehicle
 *     special tables vehicleSpecialStartingAmmo / vehicleSpecialHandlers).
 *   - Read by collectWeaponAmmo (src/collect_weapon_ammo.c), vehicle_hud_text.c,
 *     and initProjectile (src/projectile_init.c:218).
 *   - Immediately followed by projectileDefinitions (0x8007E238) and
 *     vehicleSpecialHandlers (0x8007E4D8).
 */
#include "weapon_slot.h"

extern char weaponFireLabel[]; /* "FIRE" */
extern const char fireMissileName[]; /* "FIRE MISSILE" */
extern char weaponHomingLabel[]; /* "HOMING" */
extern const char homingMissileName[]; /* "HOMING MISSILE" */
extern char weaponPowerLabel[]; /* "POWER" */
extern const char powerMissileName[]; /* "POWER MISSILE" */
extern char weaponFreezeLabel[]; /* "FREEZE" */
extern const char freezeMissileName[]; /* "FREEZE MISSILE" */
extern char weaponNapalmLabel[]; /* "NAPALM" */
extern char weaponRemoteLabel[]; /* "REMOTE" */
extern const char remoteBombName[]; /* "REMOTE BOMB" */
extern const char ricochetName[]; /* "RICOCHET" */
extern char weaponSpeedLabel[]; /* "SPEED" */
extern const char speedMissileName[]; /* "SPEED MISSILE" */
extern char weaponRainLabel[]; /* "RAIN" */
extern const char rainMissileName[]; /* "RAIN MISSILE" */
extern char weaponMortarLabel[]; /* "MORTAR" */
extern char weaponRadarLabel[]; /* "RADAR" */
extern const char energyBeamName[]; /* "ENERGY BEAM" */
extern char weaponEyeLabel[]; /* "EYE" */
extern const char spaceshipName[]; /* "SPACESHIP" */
extern const char lightningName[]; /* "LIGHTNING" */
extern char weaponDummy2Label[]; /* "DUMMY2" */
extern char weaponDummyLabel[]; /* "DUMMY" */
extern char weaponSpecialLabel[]; /* "SPECIAL" */

WeaponDefinition weaponDefinitions[16] = {
    /*  0 */ { weaponFireLabel, fireMissileName, 2, 10, ENTITY_PROJECTILE,  0,  1, fireSelectedProjectile }, /* FIRE / FIRE MISSILE */
    /*  1 */ { weaponHomingLabel, homingMissileName, 0, 10, ENTITY_PROJECTILE,  1,  3, fireSelectedProjectile }, /* HOMING / HOMING MISSILE */
    /*  2 */ { weaponPowerLabel, powerMissileName, 0,  5, ENTITY_PROJECTILE,  2,  2, fireSelectedProjectile }, /* POWER / POWER MISSILE */
    /*  3 */ { weaponFreezeLabel, freezeMissileName, 0, 10, ENTITY_PROJECTILE,  3,  2, fireSelectedProjectile }, /* FREEZE / FREEZE MISSILE */
    /*  4 */ { weaponNapalmLabel, weaponNapalmLabel, 1, 10, ENTITY_PROJECTILE,  4,  6, fireSelectedProjectile }, /* NAPALM */
    /*  5 */ { weaponRemoteLabel, remoteBombName, 0,  5, ENTITY_GROUND_EFFECT,  0,  7, toggleRemoteBomb },          /* REMOTE / REMOTE BOMB */
    /*  6 */ { ricochetName, ricochetName, 0,  3, ENTITY_PROJECTILE,  5,  4, fireSelectedProjectile }, /* RICOCHET */
    /*  7 */ { weaponSpeedLabel, speedMissileName, 0, 30, ENTITY_PROJECTILE,  6,  8, fireSelectedProjectile }, /* SPEED / SPEED MISSILE */
    /*  8 */ { weaponRainLabel, rainMissileName, 0, 10, ENTITY_PROJECTILE,  7,  9, ToggleAttachedEntity },   /* RAIN / RAIN MISSILE */
    /*  9 */ { weaponMortarLabel, weaponMortarLabel, 0, 10, ENTITY_PROJECTILE,  8, 10, fireSelectedProjectile }, /* MORTAR */
    /* 10 */ { weaponRadarLabel, energyBeamName, 0, 10, ENTITY_GROUND_EFFECT,  1, 11, fireRadarBeam },          /* RADAR / ENERGY BEAM */
    /* 11 */ { weaponEyeLabel, energyBeamName, 0, 10, ENTITY_GROUND_EFFECT,  1, 12, toggleEyeMarker },        /* EYE / ENERGY BEAM */
    /* 12 */ { spaceshipName, energyBeamName, 0, 10, ENTITY_GROUND_EFFECT,  1, 13, fireSpaceshipWeapon },          /* SPACESHIP / ENERGY BEAM */
    /* 13 */ { lightningName, lightningName, 0, 10, ENTITY_ROTATING_QUAD,  0,  5, fireMapLightning },          /* LIGHTNING */
    /* 14 */ { weaponDummy2Label, weaponDummyLabel, 0, 10, ENTITY_PROJECTILE, 13, 13, fireSelectedProjectile }, /* DUMMY2 / DUMMY */
    /* 15 */ { weaponSpecialLabel, weaponSpecialLabel, 0, 10, ENTITY_PROJECTILE, 13, 16, fireSelectedProjectile }, /* SPECIAL (overridden per vehicle) */
};
