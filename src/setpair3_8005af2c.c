#include "gpu_packet_init.h"
#include "common.h"

void SetPolyFT4(u8 *p) {
    p[3] = 0x9;
    p[7] = 0x2C;
}
