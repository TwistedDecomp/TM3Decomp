#ifndef ENTITY_VOICE_H
#define ENTITY_VOICE_H

#include "entity_storage.h"
#include "tracked_sound.h"
#include "spu_voice.h"
#include "player_view.h"

s32 calculateSpatialVolume(s32 distance, s32 volumeQ8, s32 localX, s32 localZ,
                           s16 *left, s16 *right);

void updateSoundVoices(void);
s32 calculateDopplerPitch(PlayerView *listener, TrackedSound *state);

/* Payload addresses in this list are one header past the node address. */
static inline TrackedSound *voiceState(EntityHeader *node) {
    return (TrackedSound *)((u32)node + sizeof(EntityHeader));
}

static inline EntityHeader *nextVoice(TrackedSound *state) {
    EntityHeader *owner = (EntityHeader *)((u32)state - sizeof(EntityHeader));
    return owner->next;
}

#endif
