#include "spu_voice.h"

void setSampleVoicePitchAndVolume(s32 voice, s32 pitch, s32 left, s32 right) {
    setSampleVoicePitch(voice, pitch);
    setSampleVoiceVolume(voice, left, right);
}
