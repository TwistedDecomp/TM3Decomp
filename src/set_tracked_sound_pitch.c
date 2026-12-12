#include "tracked_sound.h"

void setTrackedSoundPitch(TrackedSound *sound, s32 pitch) {
    sound->pitch = pitch;
    sound->flags |= SOUND_WITH_PITCH;
}
