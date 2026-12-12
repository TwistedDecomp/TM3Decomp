#ifndef TM3_MAP_SETTINGS_H
#define TM3_MAP_SETTINGS_H

#include "common.h"

typedef struct {
    s16 low, high;
} RenderLimits;

/* Each angular sector owns three rows in increasing target-distance order. */
enum {
    AI_NARROW_FRONT = 0, AI_WIDE_FRONT = 3,
    AI_NARROW_REAR = 6, AI_WIDE_REAR = 9,
    AI_TARGET_GROUPS = 12, AI_ACTION_CHOICES = 16
};

typedef struct {
    s32 weight;
    u8 actions[AI_ACTION_CHOICES];
} VehicleActionWeights;

typedef struct {
    u8 backgroundColor[3];
    u8 textColor[3];
    u8 titleTextColor[3];
    u8 titleBandColors[4][3];
    u8 color15[3];
    VehicleActionWeights actionWeights[AI_TARGET_GROUPS];
    s16 actionIntervalScale, alternateIntervalDivisor;
    s16 healthRespawn, weaponRespawn, hardHealthRespawn;
    u8 reserved112[4];
    u16 pathInterval[3];
    struct {
        u8 limit, reserved;
    } pursuitLimits[3];
    u16 pickupHealthThreshold[3];
    u8 reserved128[2];
    u8 spawnCount;
    u8 reinforcementThreshold;
    RenderLimits single, split;
} MapSettings;

extern MapSettings *activeMapSettings;

#endif
