#ifndef TM3_BURST_PARTICLE_H
#define TM3_BURST_PARTICLE_H

#include "effect_position.h"
#include "terrain_frames.h"


typedef struct {
    EffectPosition velocity;
    u16 ticksPerFrame;
    EffectPosition position;
    u16 ticks;
    s16 sound, soundPitch;
    s16 width, height;
    union {
        u32 word;
        struct { u8 red, green, blue, frame; } channels;
    } color;
    TerrainFrameSet *sequence;
} BurstParticle;

/* Six sprite-frame sets, each with nine effect variants. */
typedef struct {
    u16 sound;  /* 0xFFFF becomes -1 in the particle payload */
    u16 pitch;
} BurstAttachment;

extern BurstAttachment burstAttachments[6 * 9];
extern u32 burstColors[6];

#endif
