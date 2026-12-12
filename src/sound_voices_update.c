#include "entity_spawn.h"
#include "octagonal_distance.h"
#include "entity_voice.h"
#include "battle_state.h"
#include "gte_long_vector.h"

#define VOICE_COUNT 24

typedef struct {
    TrackedSound *state;
    s32 distance;
    TransformVector offset;
    PlayerView *listener;
} VoiceCandidate;

static inline u32 voiceBit(s32 voice) {
    return 1u << voice;
}

#define VOICE_POSITION_DELTA(dest, current, previous) { \
    TransformVector *out = (dest); \
    const EffectPosition *first = (current); \
    const TransformVector *second = (previous); \
    s32 x = first->x; \
    s32 y = first->y; \
    s32 z = first->z; \
    s32 dx = second->x; \
    s32 dy = second->y; \
    s32 dz = second->z; \
    x = (u32)x - dx; \
    y = (u32)y - dy; \
    z = (u32)z - dz; \
    out->x = x; \
    out->y = y; \
    out->z = z; \
}

#define COPY_OFFSET(out, in) { \
    const TransformVector *from = (in); \
    TransformVector *to = (out); \
    s32 x = from->x, y = from->y, z = from->z; \
    to->x = x; \
    to->y = y; \
    to->z = z; \
}

#define STORE_VOICE_CANDIDATE(dest, sound, range, displacement, view) { \
    VoiceCandidate *candidateToStore = (dest); \
    candidateToStore->state = (sound); \
    candidateToStore->distance = (range); \
    COPY_OFFSET(&candidateToStore->offset, (displacement)); \
    candidateToStore->listener = (view); \
}

void updateSoundVoices(void) {
    TransformVector nearestOffset;
    TransformVector offset;
    VoiceCandidate candidates[VOICE_COUNT];
    TrackedSound *owners[VOICE_COUNT];
    u8 status[VOICE_COUNT];
    TrackedSound *state;
    /* Retail retains the last selected listener and displacement. */
    PlayerView *nearestListener;
    TransformVector local;
    s16 left, right;
    s32 i, count, slot, farthest, distanceToListener;
    s32 pitch;
    u32 active;

    {
        s32 voice;
        for (voice = VOICE_COUNT - 1; voice >= 0; --voice)
            owners[voice] = 0;
    }

    count = 0;
    state = (TrackedSound *)entityPayloadFromHeader(attachedEntityList);
    while (entityHeaderFromPayload(state)) {
        if (state->voice >= 0) {
            owners[state->voice] = state;
        }
        if (state->flags & SOUND_SPATIAL_MASK) {
            distanceToListener = 0x7fffffff;
            {
                s32 j;
                for (j = 0; j < gBattleState.viewportCount; ++j) {
                    s32 distance;

                    VOICE_POSITION_DELTA(&offset, &state->current, &playerViews[j].position);
                    distance = approximateDistance3D(offset.x, offset.y, offset.z);
                    if (distance < distanceToListener) {
                        distanceToListener = distance;
                        COPY_OFFSET(&nearestOffset, &offset);
                        nearestListener = &playerViews[j];
                    }
                }
            }
        } else {
            distanceToListener = 0;
            nearestListener = 0;
        }
        if (count < VOICE_COUNT) {
            STORE_VOICE_CANDIDATE(&candidates[count], state, distanceToListener,
                                  &nearestOffset, nearestListener);
            count++;
        } else {
            farthest = -1;
            for (i = 0; i < count; ++i) {
                if (farthest < candidates[i].distance) {
                    farthest = candidates[i].distance;
                    slot = i;
                }
            }
            if (distanceToListener < farthest) {
                STORE_VOICE_CANDIDATE(&candidates[slot], state, distanceToListener,
                                      &nearestOffset, nearestListener);
            }
        }
        state = (TrackedSound *)entityPayloadFromHeader(nextVoice(state));
    }

    SpuGetAllKeysStatus(status);
    active = 0;
    for (i = 0; i < count; ++i) {
        s32 voice;

        state = candidates[i].state;
        voice = state->voice;
        if (voice < 0) {
            continue;
        }
        if (status[voice] == 3 || !status[voice]) {
            SpuSetKey(0, voiceBit(voice));
            if (sampleRestartsOnVoiceEnd(state->sound) == 0) {
                requestEntityRemoval(state);
            } else {
                state->voice = -1;
            }
            continue;
        }
        if (candidates[i].listener) {
            ApplyMatrixLV(&candidates[i].listener->view, &candidates[i].offset, &local);
            calculateSpatialVolume(candidates[i].distance, state->volume, local.x, local.z,
                          &left, &right);
            setSampleVoiceVolume(state->voice, left, right);
            if (state->flags & SOUND_SPATIAL_MASK) {
                pitch = calculateDopplerPitch(candidates[i].listener, state);
            } else {
                pitch = state->pitch;
            }
            setSampleVoicePitch(state->voice, pitch);
        } else {
            setSampleVoiceVolume(voice, 0x3fff, 0x3fff);
        }
        active |= voiceBit(state->voice);
    }

    for (i = 0; i < count; ++i) {
        VoiceCandidate *candidate = &candidates[i];
        s32 voice, position;

        state = candidate->state;
        if (state->voice >= 0) {
            continue;
        }
        for (voice = 0; active & (1 << voice); ++voice) {
        }
        state->voice = voice;
        /* The owner snapshot can still refer to this sound when it restarts. */
        if (owners[voice]) {
            owners[voice]->voice = -1;
        }
        if (candidate->listener) {
            ApplyMatrixLV(&candidate->listener->view, &candidate->offset, &local);
            calculateSpatialVolume(candidate->distance, state->volume, local.x, local.z,
                          &left, &right);
        } else {
            left = right = 0x3fff;
        }
        if (state->flags & SOUND_SPATIAL_MASK) {
            pitch = calculateDopplerPitch(candidate->listener, state);
        } else {
            pitch = state->pitch;
        }
        if (state->lifetime > 0) {
            position = (s32)((u32)state->age << 12) / state->lifetime;
        } else {
            position = 0;
        }
        startSampleVoice(state->sound, position, state->voice, pitch, left, right);
        active |= 1 << state->voice;
    }
    SpuSetKey(0, ~active);
}
