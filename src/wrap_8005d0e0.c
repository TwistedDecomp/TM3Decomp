#include "disc_callback.h"

extern void DeliverEvent(u32, s32);

void deliverCdSyncEvent(u8 status, u8 *result) {
    DeliverEvent(0xF0000003, 0x20);
}
