#include "tracked_sound.h"

TrackedSound *findTrackedSound(void *owner, s32 sound) {
    return findTrackedSoundInRange(owner, sound, sound);
}
