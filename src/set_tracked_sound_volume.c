#include "tracked_sound.h"

void setTrackedSoundVolume(TrackedSound *sound, s32 volume) {
    sound->volume = volume;
    sound->flags |= SOUND_WITH_VOLUME;
}
