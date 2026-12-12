#include "common.h"

typedef struct {
    u16 onLow, onHigh, offLow, offHigh;
} SpuKeyRegisters;

extern volatile SpuKeyRegisters _spu_RQ;
extern u32 _spu_env, _spu_keystat;
extern volatile u32 _spu_RQmask, _spu_RQvoice;
extern volatile u16 *_spu_RXX;

void SpuSetKey(s32 on, u32 voices) {
    u32 high;
    voices &= 0xFFFFFF;
    high = voices >> 16;

    switch (on) {
    case 1:
        if (_spu_env & 1) {
            _spu_RQ.onLow = voices;
            _spu_RQ.onHigh = high;
            _spu_RQmask |= 1;
            _spu_RQvoice |= voices;
            if (_spu_RQ.offLow & voices)
                _spu_RQ.offLow &= ~voices;
            if (_spu_RQ.offHigh & high)
                _spu_RQ.offHigh &= ~high;
        } else {
            _spu_RXX[0x188 / 2] = voices;
            _spu_RXX[0x18A / 2] = high;
            _spu_keystat |= voices;
        }
        break;
    case 0:
        if (_spu_env & 1) {
            _spu_RQ.offLow = voices;
            _spu_RQ.offHigh = high;
            _spu_RQmask |= 1;
            _spu_RQvoice &= ~voices;
            if (_spu_RQ.onLow & voices)
                _spu_RQ.onLow &= ~voices;
            if (_spu_RQ.onHigh & high)
                _spu_RQ.onHigh &= ~high;
        } else {
            _spu_RXX[0x18C / 2] = voices;
            _spu_RXX[0x18E / 2] = high;
            _spu_keystat &= ~voices;
        }
    }
}
