#include "spu_voice.h"
#include "structs.h"

s32 sampleLengthUnits(s32 sample) {
    SoundSample *base = soundSamples;
    return base[sample].lengthUnits;
}
