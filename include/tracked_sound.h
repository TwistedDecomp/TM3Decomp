#ifndef TM3_TRACKED_SOUND_H
#define TM3_TRACKED_SOUND_H

#include "effect_position.h"

enum TrackedSoundFlags {
    SOUND_WITH_OWNER = 0x01,
    SOUND_WITH_POSITION = 0x02,
    SOUND_WITH_PITCH = 0x04,
    SOUND_WITH_VOLUME = 0x08,
    SOUND_VARY_PITCH = 0x10,
    SOUND_FOLLOW_OWNER = 0x20,
    SOUND_SPATIAL_MASK = SOUND_WITH_OWNER | SOUND_WITH_POSITION
};

typedef struct TrackedSound {
    s32 sound;
    u8 *tracked;
    s32 voice;
    u32 flags;
    EffectPosition previous;
    s16 pad16;
    EffectPosition current;
    s16 pad1E;
    s32 age, lifetime;
    s16 pitch;
    u16 volume;
} TrackedSound;

void setTrackedSoundVolume(TrackedSound *sound, s32 volume);
void setTrackedSoundPitch(TrackedSound *sound, s32 pitch);
TrackedSound *findTrackedSoundInRange(void *owner, s32 firstSound, s32 lastSound);
TrackedSound *findTrackedSound(void *owner, s32 sound);

#endif
