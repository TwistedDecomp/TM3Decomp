#ifndef TM3_SPU_PITCH_H
#define TM3_SPU_PITCH_H

#include "common.h"

enum {
    SPU_NOTE_UNITS = 128,
    SPU_OCTAVE_UNITS = 12 * SPU_NOTE_UNITS,
    SPU_PITCH_INTERVAL = 32,
    SPU_UNITY_PITCH = 0x1000,
    SPU_INTERVAL_FACTOR = 0x103B
};

/* Each quarter-semitone advances the Q12 factor. Products wrap at 32 bits. */
static inline u32 interpolateSpuPitch(u32 base, u32 steps) {
    u32 upper, lower;
    s32 intervals;
    u32 factor, fraction;
    s32 i;

    lower = base << 12;
    factor = SPU_INTERVAL_FACTOR;
    intervals = steps / SPU_PITCH_INTERVAL;
    fraction = steps % SPU_PITCH_INTERVAL;
    upper = base * factor;
    i = 0;
    if (intervals != 0) {
        do {
            lower = base * factor;
            factor *= SPU_INTERVAL_FACTOR;
            factor >>= 12;
            upper = base * factor;
            ++i;
        } while (i < intervals);
    }
    return (lower + ((upper - lower) >> 5) * fraction) >> 12;
}

u32 _spu_2pitch(s32 base, u32 steps);
u16 _spu_note2pitch(u16 centerNote, u16 centerFraction, u16 note, u16 fraction);
s32 _spu_pitch2note(u16 centerNote, u16 centerFraction, u16 pitch);

#endif
