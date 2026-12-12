#include "spu_transfer.h"
#include "spu_voice.h"

extern int _spu_keystat;

void SpuGetAllKeysStatus(u8 *status) {
    int n = 24;
    int i = 0;
    u8 *p;
    do {
        u16 envelope = _spu_RXX[i * 8 + 6];
        int mask = 1 << i;
        p = status + i;
        if (_spu_keystat & mask) {
            if (envelope) *p = 1;
            else *p = 3;
        } else {
            if (envelope) *p = 2;
            else *p = 0;
        }
        i++;
    } while (i < n);
}
