#include "spu_voice.h"
#include "structs.h"

s32 sampleRestartsOnVoiceEnd(s32 sample) {
    SoundSample *base = soundSamples;
    return base[sample].restartOnVoiceEnd;
}
