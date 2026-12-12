#ifndef TM3_WEAPON_SLOT_H
#define TM3_WEAPON_SLOT_H

#include "entity_spawn.h"

enum {
    WEAPON_SLOT_FIRE = 0, WEAPON_SLOT_HOMING = 1, WEAPON_SLOT_POWER = 2,
    WEAPON_SLOT_FREEZE = 3, WEAPON_SLOT_NAPALM = 4, WEAPON_SLOT_REMOTE = 5,
    WEAPON_SLOT_RICOCHET = 6, WEAPON_SLOT_SPEED = 7, WEAPON_SLOT_RAIN = 8,
    WEAPON_SLOT_MORTAR = 9, WEAPON_SLOT_RADAR = 10, WEAPON_SLOT_EYE = 11,
    WEAPON_SLOT_SPACESHIP = 12, WEAPON_SLOT_LIGHTNING = 13,
    WEAPON_SLOT_DUMMY2 = 14, WEAPON_SLOT_SPECIAL = 15, WEAPON_SLOT_COUNT = 16
};

typedef struct Entity *WeaponAction(u8 *owner, s32 mode);
/* A slot supplies two O32 words and discards any return value. The stock
 * weapon definitions below all refer to functions returning Entity pointers. */
typedef void (*WeaponHandler)(u8 *owner, s32 mode);

/* Callbacks used by the 16 entries of the stock weapon definition table. */
WeaponAction toggleRemoteBomb, ToggleAttachedEntity;
WeaponAction fireMapLightning, fireSpaceshipWeapon, toggleEyeMarker, fireRadarBeam;
WeaponAction fireSelectedProjectile;

typedef struct {
    const char *shortName, *fullName;
    u8 startingAmmo, capacity, entityKind, variant;
    s32 hudModelIndex;
    WeaponAction *handler;
} WeaponDefinition;

typedef struct {
    s16 ammo, entityKind, variant, cooldown;
    struct Entity *active;
    WeaponHandler handler;
} WeaponSlot;

extern WeaponDefinition weaponDefinitions[];

#endif
