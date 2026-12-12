#include "spu_voice.h"

void setSampleVoicePitch(s32 voice, u32 pitch) {
    SpuSetVoicePitch(voice, pitch & 0xFFFF);
}
