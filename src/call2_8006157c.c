#include "spu_voice.h"

void SpuSetKeyOnWithAttr(SpuVoiceAttr *attributes) {
    SpuSetVoiceAttr(attributes);
    SpuSetKey(1, attributes->voices);
}
