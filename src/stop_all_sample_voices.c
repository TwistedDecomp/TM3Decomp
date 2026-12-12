#include "entity_voice.h"

void stopAllSampleVoices(void) {
    EntityHeader *node = attachedEntityList;
    TrackedSound *state;

    state = voiceState(node);
    if (node) {
        do {
            EntityHeader *next = nextVoice(state);
            state->voice = -1;
            state = voiceState(next);
        } while (state != voiceState(0));
    }
    SpuSetKey(0, SPU_ALL_VOICES);
}
