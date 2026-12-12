#include "gpu_packet_init.h"
#include "common.h"

void SetTile(u8 *p) {
    p[3] = 0x3;
    p[7] = 0x60;
}
