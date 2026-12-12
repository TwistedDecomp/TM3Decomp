#include "hud_message_queue.h"

#include "battle_state.h"
extern s32 formatGameString(char *dst, const char *format, char *args);

s32 hudWeaponRotationAngle = 0;
s32 hudMessageLimit = 0;

void appendHudMessage(s32 player, const char *format, char *args) {
    if (player >= HUD_MESSAGE_PLAYERS || player >= gBattleState.viewportCount) {
        return;
    }

    if (hudMessageQueues[player].count == hudMessageLimit) {
        discardOldestHudMessage(player);
        hudMessageQueues[player].ticksRemaining = HUD_MESSAGE_TICKS;
    } else if (hudMessageQueues[player].count == 0) {
        hudMessageQueues[player].ticksRemaining = HUD_MESSAGE_TICKS;
    }
    formatGameString(hudMessageQueues[player].messages[hudMessageQueues[player].count], format, args);
    hudMessageQueues[player].count++;
}

void resetHudMessageQueues(void) {
    s32 i, count, limit;

    for (i = HUD_MESSAGE_PLAYERS - 1; i >= 0; --i) {
        hudMessageQueues[i].count = 0;
    }
    count = gBattleState.viewportCount;
    if (count < 2) {
        limit = HUD_MESSAGE_ROWS;
        if (count < 0) {
            limit = 1;
        }
    } else {
        limit = 1;
    }
    hudMessageLimit = limit;
    hudWeaponRotationAngle = 0;
}

void updateHudMessageTimers(void) {
    s32 i;

    if (gBattleState.requestingPlayer) {
        return;
    }
    hudWeaponRotationAngle = (hudWeaponRotationAngle + 0x44) & 0xFFF;
    for (i = 0; i < gBattleState.viewportCount; ++i) {
        HudMessageQueue *queue = &hudMessageQueues[i];
        if (queue->count && --queue->ticksRemaining <= 0) {
            discardOldestHudMessage(i);
            queue->ticksRemaining = HUD_MESSAGE_TICKS;
        }
    }
}
