#ifndef TM3_PROJECTILE_TUNING_H
#define TM3_PROJECTILE_TUNING_H

#include "common.h"

enum { PROJECTILE_VARIANT_COUNT = 24 };

/* Runtime arrays in BSS, indexed by kind-8 projectile variant. */
#define projectileImpactImpulse D_8008A4D0
#define projectileTrailMode D_8008A570
#define projectileContactRadius D_8008A588
#define projectileTrailInterval D_8008A5B8
#define projectileTrailGreen D_8008A5E8
#define projectileImpactBurstSize D_8008A600
#define projectileShadowFrontWidth D_8008A630
#define projectileTrailRadius D_8008A648
#define projectileImpactLift D_8008A678
#define projectileTrailCount D_8008A718
#define projectileLaunchRecoil D_8008A748
#define projectileBaseDamage D_8008A7A8
#define projectileTurnLimit D_8008A7D8
#define projectileShadowRearWidth D_8008A808
#define projectileShadowLength D_8008A820
#define projectileFullTurnStrength D_8008A890
#define projectileAimOffsetX D_8008A900
#define projectileAimOffsetY D_8008A930
#define projectileAimOffsetZ D_8008A960
#define projectileTrailRed D_8008A990
#define projectileInitialSpread D_8008A9A8
#define projectileLifetimeQ12 D_8008AA18
#define projectileLaunchSpeed D_8008AA78
#define projectileTrailBlue D_8008AAD8

extern s32 projectileImpactImpulse[PROJECTILE_VARIANT_COUNT];
extern u8 projectileTrailMode[PROJECTILE_VARIANT_COUNT];
extern s16 projectileContactRadius[PROJECTILE_VARIANT_COUNT];
extern u16 projectileTrailInterval[PROJECTILE_VARIANT_COUNT];
extern u8 projectileTrailGreen[PROJECTILE_VARIANT_COUNT];
extern u16 projectileImpactBurstSize[PROJECTILE_VARIANT_COUNT];
extern u8 projectileShadowFrontWidth[PROJECTILE_VARIANT_COUNT];
extern u16 projectileTrailRadius[PROJECTILE_VARIANT_COUNT];
extern s32 projectileImpactLift[PROJECTILE_VARIANT_COUNT];
extern u16 projectileTrailCount[PROJECTILE_VARIANT_COUNT];
extern s32 projectileLaunchRecoil[PROJECTILE_VARIANT_COUNT];
extern s16 projectileBaseDamage[PROJECTILE_VARIANT_COUNT];
extern u16 projectileTurnLimit[PROJECTILE_VARIANT_COUNT];
extern u8 projectileShadowRearWidth[PROJECTILE_VARIANT_COUNT];
extern u16 projectileShadowLength[PROJECTILE_VARIANT_COUNT];
extern u16 projectileFullTurnStrength[PROJECTILE_VARIANT_COUNT];
extern s16 projectileAimOffsetX[PROJECTILE_VARIANT_COUNT];
extern s16 projectileAimOffsetY[PROJECTILE_VARIANT_COUNT];
extern s16 projectileAimOffsetZ[PROJECTILE_VARIANT_COUNT];
extern u8 projectileTrailRed[PROJECTILE_VARIANT_COUNT];
extern u16 projectileInitialSpread[PROJECTILE_VARIANT_COUNT];
extern u32 projectileLifetimeQ12[PROJECTILE_VARIANT_COUNT];
extern u32 projectileLaunchSpeed[PROJECTILE_VARIANT_COUNT];
extern u8 projectileTrailBlue[PROJECTILE_VARIANT_COUNT];

#endif
