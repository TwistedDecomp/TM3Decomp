#include "gte_rotation.h"
#include "entity_voice.h"

s32 calculateSpatialVolume(s32 distance, s32 volumeQ8, s32 localX, s32 localZ,
                           s16 *left, s16 *right) {
    s32 level;
    s32 sign;
    s32 magnitude;
    s32 angle;
    s32 rightLevel;
    s32 leftLevel;

    if (distance >= 0x400) {
        s32 t;
        distance -= 0x3FF;
        t = distance / 2;
        t += 0x1FF8;
        level = distance + t;
    } else {
        level = distance << 3;
    }
    if (level >= 0x6000) {
        level = 0x5FFF;
    }
    level = 0x5FFF - level;

    volumeQ8 &= 0xFFFF;
    if (volumeQ8 != 0) {
        level = level * volumeQ8;
        level = level / 256;
        if (level >= 0x6000) {
            level = 0x5FFF;
        }
    }

    sign = localZ >> 31;
    magnitude = (localZ ^ sign) - sign;
    angle = ratan2(localX, magnitude / 8);

    leftLevel = (level * (0x400 - angle)) / 2048;
    rightLevel = (level * (angle + 0x400)) / 2048;

    if (leftLevel >= 0x6000) {
        leftLevel = 0x5FFF;
    }
    if (rightLevel >= 0x6000) {
        rightLevel = 0x5FFF;
    }

    if (localZ < 0) {
        if (rightLevel < leftLevel) {
            leftLevel = -leftLevel;
        } else {
            rightLevel = -rightLevel;
        }
    }

    *left = leftLevel;
    *right = rightLevel;
    return level;
}
