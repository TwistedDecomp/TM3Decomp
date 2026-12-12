#include "gpu_packet_init.h"
#include "common.h"

void SetPolyGT4(u8 *p) {
    p[3] = 0xC;
    p[7] = 0x3C;
}
