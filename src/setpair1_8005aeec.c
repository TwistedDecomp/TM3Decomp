#include "gpu_packet_init.h"
#include "common.h"

void SetPolyF3(u8 *p) {
    p[3] = 0x4;
    p[7] = 0x20;
}
