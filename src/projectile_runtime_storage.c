/* Runtime BSS represented by zeros in the retail file padding. */
#include "projectile_tuning.h"

#define STORAGE(name) __attribute__((section(".sdata." #name)))

s32 projectileImpactImpulse[PROJECTILE_VARIANT_COUNT] STORAGE(projectileImpactImpulse) = { 0 };
u8 projectileTrailMode[PROJECTILE_VARIANT_COUNT] STORAGE(projectileTrailMode) = { 0 };
s16 projectileContactRadius[PROJECTILE_VARIANT_COUNT] STORAGE(projectileContactRadius) = { 0 };
u16 projectileTrailInterval[PROJECTILE_VARIANT_COUNT] STORAGE(projectileTrailInterval) = { 0 };
u8 projectileTrailGreen[PROJECTILE_VARIANT_COUNT] STORAGE(projectileTrailGreen) = { 0 };
u16 projectileImpactBurstSize[PROJECTILE_VARIANT_COUNT] STORAGE(projectileImpactBurstSize) = { 0 };
u8 projectileShadowFrontWidth[PROJECTILE_VARIANT_COUNT] STORAGE(projectileShadowFrontWidth) = { 0 };
u16 projectileTrailRadius[PROJECTILE_VARIANT_COUNT] STORAGE(projectileTrailRadius) = { 0 };
s32 projectileImpactLift[PROJECTILE_VARIANT_COUNT] STORAGE(projectileImpactLift) = { 0 };
u16 projectileTrailCount[PROJECTILE_VARIANT_COUNT] STORAGE(projectileTrailCount) = { 0 };
s32 projectileLaunchRecoil[PROJECTILE_VARIANT_COUNT] STORAGE(projectileLaunchRecoil) = { 0 };
s16 projectileBaseDamage[PROJECTILE_VARIANT_COUNT] STORAGE(projectileBaseDamage) = { 0 };
u16 projectileTurnLimit[PROJECTILE_VARIANT_COUNT] STORAGE(projectileTurnLimit) = { 0 };
u8 projectileShadowRearWidth[PROJECTILE_VARIANT_COUNT] STORAGE(projectileShadowRearWidth) = { 0 };
u16 projectileShadowLength[PROJECTILE_VARIANT_COUNT] STORAGE(projectileShadowLength) = { 0 };
u16 projectileFullTurnStrength[PROJECTILE_VARIANT_COUNT] STORAGE(projectileFullTurnStrength) = { 0 };
s16 projectileAimOffsetX[PROJECTILE_VARIANT_COUNT] STORAGE(projectileAimOffsetX) = { 0 };
s16 projectileAimOffsetY[PROJECTILE_VARIANT_COUNT] STORAGE(projectileAimOffsetY) = { 0 };
s16 projectileAimOffsetZ[PROJECTILE_VARIANT_COUNT] STORAGE(projectileAimOffsetZ) = { 0 };
u8 projectileTrailRed[PROJECTILE_VARIANT_COUNT] STORAGE(projectileTrailRed) = { 0 };
u16 projectileInitialSpread[PROJECTILE_VARIANT_COUNT] STORAGE(projectileInitialSpread) = { 0 };
u32 projectileLifetimeQ12[PROJECTILE_VARIANT_COUNT] STORAGE(projectileLifetimeQ12) = { 0 };
u32 projectileLaunchSpeed[PROJECTILE_VARIANT_COUNT] STORAGE(projectileLaunchSpeed) = { 0 };
u8 projectileTrailBlue[PROJECTILE_VARIANT_COUNT] STORAGE(projectileTrailBlue) = { 0 };
