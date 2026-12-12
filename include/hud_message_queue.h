#ifndef TM3_HUD_MESSAGE_QUEUE_H
#define TM3_HUD_MESSAGE_QUEUE_H

#include "common.h"

enum { HUD_MESSAGE_PLAYERS = 4, HUD_MESSAGE_ROWS = 3, HUD_MESSAGE_TICKS = 60 };

typedef struct {
    s32 count;
    s32 ticksRemaining;
    char messages[HUD_MESSAGE_ROWS][64];
} HudMessageQueue;

extern HudMessageQueue hudMessageQueues[HUD_MESSAGE_PLAYERS];
extern s32 hudMessageLimit;
void resetHudMessageQueues(void);

void discardOldestHudMessage(s32 player);
void appendHudMessage(s32 player, const char *format, char *args);

void updateHudMessageTimers(void);
void queueHudMessage(s32 player, const char *format, ...);

#endif
