/*
 * Projectile variant definition table (`projectileDefinitions` / `D_8007E238`
 * at 0x8007E238..0x8007E4D8, 672 B = 24 entries x 28 B `ProjectileDefinition`).
 *
 * Consumer & mutability evidence:
 *   - Read by initProjectile (src/projectile_init.c:160):
 *       effect->definition = &D_8007E238[kind];
 *   - Dispatched per tick/draw/destroy/impact via updateProjectileFromDefinition (+0x08),
 *     drawProjectileFromDefinition (+0x0C), destroyProjectileFromDefinition (+0x10), and resolveProjectileImpact (+0x14, +0x18).
 *   - Mutable at runtime: initializeVehicleWeapons (src/vehicle_weapons.c:60)
 *     writes D_8007E304 (= &projectileDefinitions[7].update, offset +0xCC) to
 *     updateHomingProjectile when option 13 (`isCheatEnabled(CHEAT_HOMING_RAIN)`) is enabled.
 *   - Retail aliases D_8007E238 and D_8007E304 are preserved in tools/ld_placements.txt.
 *   - Variants 0..8 cover standard pickups; variants 14..23 cover vehicle specials.
 */
#include "entity_storage.h"
#include "vehicle_projectile.h"

extern void freezeProjectileVictim(u8 *, u8 *);
extern void spawnFreezeSurfaceBurst(u8 *, s32);
extern void applyNapalmVehicleContact(u8 *, u8 *);
extern void spawnNapalmSurfaceEffects(u8 *, s32);
extern void spawnMortarVehicleBurst(u8 *, u8 *);
extern void spawnRingAndBurst(u8 *, s32);
extern void spawnRoadkillVehicleEffects(u8 *, u8 *);
extern void spawnPairedEffects(u8 *, s32);

ProjectileDefinition projectileDefinitions[24] = {
    /*  0: Fire Missile */
    {  15, 1880, 128, 0, updateHomingProjectile, drawMissileModel, 0, applyMissileVehicleImpact, spawnMissileSurfaceBurst },
    /*  1: Homing Missile */
    {  15, 1560, 128, 0, updateHomingProjectile, drawMissileModel, 0, applyMissileVehicleImpact, spawnMissileSurfaceBurst },
    /*  2: Power Missile */
    {  15, 1180, 160, 0, updateHomingProjectile, drawMissileModel, 0, applyMissileVehicleImpact, spawnMissileSurfaceBurst },
    /*  3: Freeze Missile (pickup slot 3; also Minion & Darkside special) */
    {   7, 1180, 128, 0, updateHomingProjectile, drawRedCrossQuadProjectile, 0, freezeProjectileVictim, spawnFreezeSurfaceBurst },
    /*  4: Napalm */
    {  13, 2000, 128, 0, updateAnimatedLateralProjectile, drawCrossQuadProjectile, 0, applyNapalmVehicleContact, spawnNapalmSurfaceEffects },
    /*  5: Ricochet */
    {  15, 1180, 128, 0, updateRicochetProjectile, drawRicochetModel, 0, applyMissileVehicleImpact, spawnMissileSurfaceBurst },
    /*  6: Speed Missile */
    {  14, 1280, 128, 0, updateHomingProjectile, drawMissileModel, 0, applyMissileVehicleImpact, spawnMissileSurfaceBurst },
    /*  7: Rain Missile (.update @ 0x8007E304 = D_8007E304, mutated by option 13) */
    {  15,  880, 128, 0, updateSteeringProjectile, drawMissileModel, spawnProjectileFan, applyMissileVehicleImpact, spawnMissileSurfaceBurst },
    /*  8: Mortar */
    {  22, 1180, 160, 0, updateAnimatedLateralProjectile, drawMortarModel, 0, spawnMortarVehicleBurst, spawnRingAndBurst },
    /*  9: No identified launcher */
    {  15, 1180, 128, 0, updateHomingProjectile, drawMissileModel, 0, applyMissileVehicleImpact, spawnMissileSurfaceBurst },
    /* 10: No identified launcher */
    {  15, 1180, 128, 0, updateHomingProjectile, drawMissileModel, 0, applyMissileVehicleImpact, spawnMissileSurfaceBurst },
    /* 11: No identified launcher */
    {  15, 1180, 128, 0, updateHomingProjectile, drawMissileModel, 0, applyMissileVehicleImpact, spawnMissileSurfaceBurst },
    /* 12: No identified launcher */
    {  15, 1880, 128, 0, updateHomingProjectile, drawMissileModel, 0, applyMissileVehicleImpact, spawnMissileSurfaceBurst },
    /* 13: Reserved DUMMY2 slot */
    {  15, 1880, 128, 0, updateHomingProjectile, drawMissileModel, 0, applyMissileVehicleImpact, spawnMissileSurfaceBurst },
    /* 14: Warthog Patriot Missile (damage scales with age in updatePatriotMissile) */
    {  15, 1200, 128, 0, updatePatriotMissile, drawMissileModel, 0, applyMissileVehicleImpact, spawnMissileSurfaceBurst },
    /* 15: Spectre Ghost Missile (clears terrainHit each tick in updateGhostMissile) */
    {  15, 1200, 128, 0, updateGhostMissile, drawMissileModel, 0, applyMissileVehicleImpact, spawnMissileSurfaceBurst },
    /* 16: Sweet Tooth Remote-Detonated Ring */
    {  15, 1200, 128, 0, updateRingProjectile, drawRingProjectile, destroyRingProjectile, applyMissileVehicleImpact, spawnMissileSurfaceBurst },
    /* 17: Roadkill Arcing Blast Projectile */
    {   0, 1880, 128, 0, updateAnimatedLateralProjectile, drawTumblingProjectileModel, 0, spawnRoadkillVehicleEffects, spawnPairedEffects },
    /* 18: Mr. Grimm Heavy Unguided Bolt */
    {  15, 1400, 128, 0, updateHomingProjectile, drawHeavyProjectileModel, 0, applyMissileVehicleImpact, spawnMissileSurfaceBurst },
    /* 19: Minion Center Homing Missile */
    {  15, 1080, 160, 0, updateHomingProjectile, drawMissileModel, 0, applyMissileVehicleImpact, spawnMissileSurfaceBurst },
    /* 20: Minion Side Homing Missile */
    {  15, 1280, 128, 0, updateHomingProjectile, drawMissileModel, 0, applyMissileVehicleImpact, spawnMissileSurfaceBurst },
    /* 21: Flower Power Spinning Homing Projectile */
    {  -1, 1280, 128, 0, updateHomingProjectile, drawFlowerPowerModel, 0, applyMissileVehicleImpact, spawnMissileSurfaceBurst },
    /* 22: Primeval Center/Left Spread Missile */
    {  15, 1080, 128, 0, updateHomingProjectile, drawTumblingProjectileModel, 0, applyMissileVehicleImpact, spawnMissileSurfaceBurst },
    /* 23: Primeval Right Spread Missile */
    {   0, 1280, 128, 0, updateHomingProjectile, drawHeavyProjectileModel, 0, applyMissileVehicleImpact, spawnMissileSurfaceBurst },
};
