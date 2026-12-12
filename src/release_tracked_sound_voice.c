#include "spu_voice.h"
#include "tracked_sound.h"


void releaseTrackedSoundVoice(TrackedSound *sound) {
    s32 voice = sound->voice;
    if (voice >= 0) {
        stopSampleVoice(voice);
    }
}
