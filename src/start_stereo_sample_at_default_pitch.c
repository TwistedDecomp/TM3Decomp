#include "spu_voice.h"
#include "structs.h"

void startStereoSampleAtDefaultPitch(s32 sample, s32 pair, s32 left0, s32 right0, s32 left1, s32 right1) {
    SoundSample *samples = soundSamples;
    startStereoSampleVoices(sample, pair, samples[sample].pitch, left0, right0, left1, right1);
}
