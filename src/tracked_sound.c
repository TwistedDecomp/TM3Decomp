#include "battle_state.h"
#include "entity_spawn_args.h"
#include "entity_storage.h"
#include "vblank.h"
#include "tracked_sound.h"
#include "spu_voice.h"


static inline void copyPosition(EffectPosition *dst, const EffectPosition *src) {
    setEffectPosition(dst, src->x, src->y, src->z);
}

s32 initializeTrackedSound(TrackedSound *effect, void *args) {
    EffectPosition *current;
    s32 sound = NEXT_SPAWN_ARG(args, s32);
    s32 pitch, duration;

    effect->flags = NEXT_SPAWN_ARG(args, s32);
    current = &effect->current;
    setEffectPosition(current, 0, 0, 0);
    if (effect->flags & SOUND_WITH_OWNER) {
        effect->tracked = NEXT_SPAWN_ARG(args, u8 *);
        if (effect->tracked) {
            u8 *owner;
            EffectPosition *position;
            effect->flags |= SOUND_FOLLOW_OWNER;
            owner = effect->tracked;
            position = (EffectPosition *)entityHeaderFromPayload(owner)->position;
            setEffectPosition(current, position->x, position->y, position->z);
        }
    } else {
        effect->tracked = 0;
    }
    if (effect->flags & SOUND_WITH_POSITION) {
        effect->current.x = NEXT_SPAWN_ARG(args, s32);
        effect->current.y = NEXT_SPAWN_ARG(args, s32);
        effect->current.z = NEXT_SPAWN_ARG(args, s32);
        effect->flags &= ~SOUND_FOLLOW_OWNER;
    }
    if (effect->flags & SOUND_WITH_PITCH) {
        pitch = NEXT_SPAWN_ARG(args, s32);
    } else {
        pitch = sampleDefaultPitch(sound);
    }
    if (effect->flags & SOUND_VARY_PITCH) {
        s32 frame = VSync(-1);
        s32 low = (u32)pitch - 128;
        pitch = (u32)low + frame % 256;
    }
    if (pitch <= 0) {
        pitch = 0x1000;
    }
    if (effect->flags & SOUND_WITH_VOLUME) {
        effect->volume = NEXT_SPAWN_ARG(args, s32);
    } else {
        effect->volume = 0x100;
    }
    effect->sound = sound;
    effect->voice = -1;
    copyPosition(&effect->previous, &effect->current);
    effect->age = 0;
    if (sampleRestartsOnVoiceEnd(sound)) {
        effect->lifetime = -1;
    } else {
        s32 length = sampleLengthUnits(sound);
        s32 scaled;
        duration = (s32)((u32)length * 5326) / pitch;
        if (gBattleState.battleMode != 2) {
            scaled = (u32)duration * 30;
        } else {
            scaled = (u32)duration * 20;
        }
        effect->lifetime = (s32)((u32)scaled + 0x800) >> 12;
    }
    effect->pitch = pitch;
    return 1;
}
