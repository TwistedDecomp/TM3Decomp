#include "projectile_tuning.h"
#include "weapon_impulse.h"

extern u32 bandImpulseMagnitudes[48];

static inline u32 magnitude(s32 value) {
    s32 sign = value >> 31;
    return ((u32)value ^ sign) - sign;
}

void buildWeaponImpulseThresholds(void) {
    u32 smallest = 0x7FFFFFFF, largest = 0;
    u32 step, i, band, value;

    for (i = 0; i < 24; ++i) {
        value = magnitude(projectileImpactImpulse[i]);
        if (value < smallest)
            smallest = value;
        if (value > largest)
            largest = value;
        value = magnitude(projectileLaunchRecoil[i]);
        if (value < smallest)
            smallest = value;
        if (value > largest)
            largest = value;
    }
    step = (largest - smallest) / 6;
    for (i = 0; i < 6; ++i)
        weaponImpulseThresholds[i] = (i + 1) * step;

    for (band = 0; band < 5; ++band) {
        u32 lower;
        s32 complete = 0;
        do {
            u32 upper;
            s32 bandCount = 0, scratchIndex = 0;
            for (i = 0; i < 24; ++i) {
                s32 duplicate = 0;
                s32 table;
                for (table = 0; table < 2; ++table) {
                    s32 j;
                    if (table)
                        value = magnitude(projectileImpactImpulse[i]);
                    else
                        value = magnitude(projectileLaunchRecoil[i]);
                    if (band == 0)
                        lower = 0;
                    else
                        lower = weaponImpulseThresholds[band - 1];
                    upper = weaponImpulseThresholds[band];
                    if (value >= upper || value <= lower)
                        continue;
                    for (j = 0; j < scratchIndex; ++j) {
                        if (bandImpulseMagnitudes[j] == value) {
                            duplicate = 1;
                            break;
                        }
                    }
                    /* A duplicate in the first table also suppresses the second
                       value for this weapon. */
                    if (!duplicate) {
                        bandCount++;
                        bandImpulseMagnitudes[scratchIndex++] = value;
                    }
                }
            }
            if (bandCount >= 9) {
                s32 width = (u32)weaponImpulseThresholds[band] - lower;
                weaponImpulseThresholds[band] -= width / 2;
            } else {
                complete = 1;
            }
        } while (!complete);
    }
}
