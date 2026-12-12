#include "spu_voice.h"
#include "structs.h"

void startSampleAtDefaultPitch(s32 sample, s32 voice, s32 left, s32 right) {
    SoundSample *samples = soundSamples;
    s16 pitch = samples[sample].pitch;
    startSampleAtPitch(sample, voice, pitch, left, right);
}
