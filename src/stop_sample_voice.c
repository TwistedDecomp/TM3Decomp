#include "entity_voice.h"

void stopSampleVoice(s32 voice) {
    EntityHeader *node = attachedEntityList;
    TrackedSound *state = voiceState(node);

    if (node) {
        do {
            if (state->voice == voice) {
                state->voice = -1;
            }
            state = voiceState(nextVoice(state));
        } while (state != voiceState(0));
    }
    SpuSetKey(0, 1 << voice);
}
