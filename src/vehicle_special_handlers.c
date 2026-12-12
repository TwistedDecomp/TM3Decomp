/*
 * Per-vehicle special-weapon handler dispatch table
 * (`vehicleSpecialHandlers` at 0x8007E4D8..0x8007E518, 64 B = 16 entries).
 *
 * Consumer & bounds evidence:
 *   - Read by initializeVehicleWeapons (src/vehicle_weapons.c:40):
 *       handler = vehicleSpecialHandlers[entity->variant];
 *   - Indexed by vehicle variant 0..15 (16 playable/boss vehicles matching
 *     the 16 CARS/*.CAR files, campaign_roster.c:65 `nextGameRandom() % 16`,
 *     and the companion 16-entry special ammo/cooldown/regen tables).
 *   - Preceded by the projectileDefinitions table (ending at 0x8007E4D8) and immediately followed
 *     by debrisPartTransform (32 B Matrix used by src/model_debris_draw.c).
 */
#include "vehicle_drill.h"
#include "vehicle_weapons.h"

/* Preserve each target address. Six routines consume only the owner word,
 * and four others return an entity pointer that firing ignores. */
WeaponHandler vehicleSpecialHandlers[16] = {
    (WeaponHandler)activateVehicleDrill,      /*  0: AUGER        (60-tick drill state) */
    (WeaponHandler)spawnVehicleEffects,       /*  1: AXEL         (moving shockwave ring, kind 9) */
    (WeaponHandler)spawnGroundVortexSpecial,  /*  2: CLUB KID     (ground vortex, kind 0x0F) */
    (WeaponHandler)fireFlameStreamSpecial,    /*  3: FIRESTARTER  (30-tick flame emitter, kind 0x13) */
    fireSpinningHomingSpecial,                /*  4: FLOWER POWER (spinning homing projectile, variant 21) */
    fireHeavyBoltSpecial,                     /*  5: MR. GRIMM    (high-damage unguided bolt, variant 18) */
    accelerateVehicleContacts,                /*  6: HAMMERHEAD   (60-tick ram/lunge state) */
    (WeaponHandler)fireQuadVolleySpecial,     /*  7: MINION       (freeze + 3 homing missiles) */
    (WeaponHandler)spawnElectricArcSpecial,   /*  8: OUTLAW       (90-tick electric arc node, kind 0x19) */
    fireArcingBlastSpecial,                   /*  9: ROADKILL     (gravity-arced blast projectile, variant 17) */
    (WeaponHandler)fireGhostMissileSpecial,   /* 10: SPECTRE      (wall-phasing homing missile, variant 15) */
    (WeaponHandler)fireSweetToothSpecial,     /* 11: SWEET TOOTH  (remote-detonated ring projectile) */
    (WeaponHandler)fireSonicWaveSpecial,      /* 12: THUMPER      (15-tick traveling wave emitter, kind 0x1E) */
    fireTriColorSpecial,                      /* 13: WARTHOG      (3 homing Patriot missiles) */
    fireFreezeFlameSpecial,                   /* 14: DARKSIDE     (freeze missile + 30-tick flame emitter) */
    (WeaponHandler)fireTripleSpreadSpecial,   /* 15: PRIMEVAL     (3 homing spread missiles) */
};
