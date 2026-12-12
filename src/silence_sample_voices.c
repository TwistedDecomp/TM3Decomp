#include "spu_voice.h"


void silenceSampleVoices(void) {
    u8 status[SPU_VOICE_COUNT];
    SpuVoiceAttr attributes;
    s32 i;

    SpuGetAllKeysStatus(status);
    attributes.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
    attributes.volumeLeft = 0;
    attributes.volumeRight = 0;
    stopSampleVoice(0);
    for (i = 0; i < SPU_VOICE_COUNT; i++) {
        if (status[i] != SPU_ON_ENV_OFF) {
            attributes.voices = 1u << i;
            SpuSetVoiceAttr(&attributes);
        }
    }
}
