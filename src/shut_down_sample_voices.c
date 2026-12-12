#include "spu_voice.h"
#include "common.h"

extern void SpuQuit(void);

void shutDownSampleVoices(void) {
    stopAllSampleVoices();
    SpuQuit();
}
