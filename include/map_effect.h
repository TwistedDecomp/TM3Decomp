#ifndef TM3_MAP_EFFECT_H
#define TM3_MAP_EFFECT_H

#include "common.h"

typedef struct {
    s8 firstFrame, frameCount;
    u8 frameDelay;
} MapSpriteSequence;

typedef struct {
    s8 surfaceKind;
    u8 reserved01[3], trailEnabled, reserved05;
    s8 quadFrame;
    u8 reserved07[2];
    s8 firstTrailSound, trailSoundCount;
    u8 movingSpriteEnabled;
    s8 mode;
    MapSpriteSequence movingSprite;
    u8 reserved10[2], spriteEnabled, reserved13;
    MapSpriteSequence sprite;
    s8 firstSpriteSound, spriteSoundCount;
    u8 fallingSpriteEnabled, reserved1A;
    MapSpriteSequence fallingSprite;
    u8 reserved1E[2];
} MapEffectEntry;

#define mapMaterials D_80089ABC
extern MapEffectEntry *mapMaterials;

#endif
