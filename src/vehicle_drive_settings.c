#include "vehicle_health.h"

DriveSettings defaultDriveSettings = {
    255, /* radarRed */
    255, /* radarGreen */
    255, /* radarBlue */
    0, /* driveAxle */
    128, /* bodyContactMass */
    256, /* wheelContactMass */
    { 15027, 0, -19024, -10793, -7945, -5866 }, /* gearRatios */
    0, /* baseTorque */
    6553600, /* initialTorque */
    18570, /* wheelScale */
    524288, /* baseBrakeTorque */
    { 0, 0, 64, 1 }, /* reserved24 */
    20971520, /* brakeTorqueRange */
    3072, /* lowerBoundScale */
    4096, /* widthAdjustment */
    4096, /* lengthAdjustment */
    0x6A4, 0x2000, /* driveSoundBasePitch, driveSoundPitchScale */
    1, /* driveSoundSample */
    0, /* firstSoundSample */
    0, 0, /* driveSoundBaseVolume, driveSoundVolumeScale */
    2048, /* collisionDamageDealtScale */
    2048, /* collisionDamageReceivedScale */
    0, /* surfaceAdjustment */
    { { 4096, 4096, 4096 }, { 4096, 4096, 4096 }, { 4096, 4096, 4096 } }, /* initialHealth */
    15, /* throttle */
    11, /* reverseThrottle */
    6000, /* pathSpeed */
    20, /* predictionScale */
    300, /* diagonalReach */
    8192, /* targetSearchRadius */
    { 0, 0, 205, 4, 102, 6, 171, 9, 0, 0 }, /* reserved5E */
    1000, /* nearDistance */
    3000, /* farDistance */
    { 0 }, /* reserved6C */
    { 10, 5, 1 }, /* baseActionInterval */
    { 0 }, /* reserved76 */
    { 228, 456, 3868, 3640 }, /* targetAngles */
    { 500, 4000, 6000 }, /* targetDistances */
    1000, /* damageTargetThreshold */
    { 0 }, /* reserved88 */
    { /* Relative weight and sixteen action probabilities per group. */
        { 9, { 30, 10, 25, 5, 0, 0, 5, 10, 0, 0, 0, 0, 0, 0, 0, 15 } },
        { 9, { 30, 10, 25, 5, 0, 0, 5, 10, 0, 0, 0, 0, 0, 0, 0, 15 } },
        { 9, { 10, 10, 10, 5, 10, 0, 10, 10, 10, 10, 0, 0, 0, 0, 0, 15 } },
        { 9, { 40, 10, 30, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 15 } },
        { 8, { 10, 40, 20, 5, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 15 } },
        { 8, { 10, 15, 10, 5, 15, 0, 10, 0, 10, 10, 0, 0, 0, 0, 0, 15 } },
        { 8, { 30, 10, 30, 5, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 15 } },
        { 8, { 10, 20, 20, 5, 0, 20, 0, 10, 0, 0, 0, 0, 0, 0, 0, 15 } },
        { 8, { 10, 10, 10, 5, 15, 15, 0, 10, 0, 10, 0, 0, 0, 0, 0, 15 } },
        { 8, { 40, 10, 30, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 15 } },
        { 8, { 20, 20, 10, 5, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 15 } },
        { 8, { 10, 10, 10, 5, 20, 20, 0, 0, 0, 10, 0, 0, 0, 0, 0, 15 } },
    },
    { { 1500, 500 }, { 1500, 500 }, { 1500, 500 } }, /* proximity */
    { 0 }, /* reserved188 */
    5735, /* turboScale */
};

extern char jumpActionLabel[];
extern char freezeActionLabel[];
extern const char rearAttackActionName[];
extern const char invisibilityActionName[];

/* The input-history matcher tests the first length direction masks in order. */
VehicleSpecialAction vehicleSpecialActions[4] = {
    { jumpActionLabel, 400, 23, 3, { ACTION_PAD_UP, ACTION_PAD_UP, ACTION_PAD_LEFT } }, /* JUMP */
    { freezeActionLabel, 1600, 23, 3, { ACTION_PAD_LEFT, ACTION_PAD_RIGHT, ACTION_PAD_UP } }, /* FREEZE */
    { rearAttackActionName, 200, 23, 3, { ACTION_PAD_LEFT, ACTION_PAD_RIGHT, ACTION_PAD_DOWN } }, /* REAR ATTACK */
    { invisibilityActionName, 1638, 23, 4, { ACTION_PAD_UP, ACTION_PAD_DOWN, ACTION_PAD_LEFT, ACTION_PAD_RIGHT } }, /* INVISIBILITY */
};
