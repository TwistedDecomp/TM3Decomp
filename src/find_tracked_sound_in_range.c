#include "entity_voice.h"

TrackedSound *findTrackedSoundInRange(void *owner, s32 firstSound, s32 lastSound) {
    TrackedSound *state;
    s32 sound;

    state = voiceState(attachedEntityList);
    /* A null list link plus the header size is the payload sentinel. */
    while (state != (TrackedSound *)sizeof(EntityHeader)) {
        if (state->tracked == owner) {
            sound = state->sound;
            if (sound >= firstSound && lastSound >= sound)
                return state;
        }
        state = voiceState(nextVoice(state));
    }
    return 0;
}
