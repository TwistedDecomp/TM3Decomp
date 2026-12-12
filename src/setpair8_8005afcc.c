#include "gpu_packet_init.h"
#include "common.h"

void SetLineG2(u8 *p) {
    p[3] = 0x4;
    p[7] = 0x50;
}
