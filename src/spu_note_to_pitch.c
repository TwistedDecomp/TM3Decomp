#include "spu_pitch.h"

u16 _spu_note2pitch(u16 centerNote, u16 centerFraction, u16 note, u16 fraction) {
    s32 distance;
    s32 octave;
    s32 magnitude;
    u16 base;
    s32 remainder;
    u32 pitch;
    s32 center;
    s32 target;

    center = (centerNote << 7) + centerFraction;
    target = (note << 7) + fraction;
    distance = target - center;
    magnitude = distance < 0 ? -distance : distance;

    octave = magnitude / SPU_OCTAVE_UNITS;
    remainder = magnitude % SPU_OCTAVE_UNITS;

    if (distance >= 0) {
        base = (u32)SPU_UNITY_PITCH << octave;
    } else {
        if (remainder != 0) {
            octave++;
            remainder = SPU_OCTAVE_UNITS - remainder;
        }
        base = SPU_UNITY_PITCH >> octave;
    }

    pitch = interpolateSpuPitch(base, remainder < 0 ? -remainder : remainder);
    if (pitch >= 0x4000)
        pitch = 0x3FFF;

    return pitch;
}
