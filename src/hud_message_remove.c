#include "hud_message_queue.h"

extern s8 *PsyqStrcpy(s8 *dst, s8 *src);

void discardOldestHudMessage(s32 player) {
    s32 i;

    for (i = 1; i < hudMessageQueues[player].count; i++) {
        PsyqStrcpy((s8 *)hudMessageQueues[player].messages[i - 1],
                      (s8 *)hudMessageQueues[player].messages[i]);
    }
    hudMessageQueues[player].count--;
}
