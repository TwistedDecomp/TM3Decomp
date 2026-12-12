#include "spu_voice.h"

void startSampleAtPitch(s32 sample, s32 voice, s32 pitch, s32 left, s32 right) {
    startSampleVoice(sample, 0, voice, pitch, left, right);
}
