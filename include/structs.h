#ifndef STRUCTS_H
#define STRUCTS_H

#include "common.h"

typedef struct {
    u32 address;
    s16 pitch;
    u8  pad6[2];
    s32 restartOnVoiceEnd;
    s32 lengthUnits;
} SoundSample;

extern SoundSample soundSamples[];

#endif
