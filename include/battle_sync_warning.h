#ifndef BATTLE_SYNC_WARNING_H
#define BATTLE_SYNC_WARNING_H

typedef struct {
    const char *lines[3];
} BattleSyncWarning;

extern const BattleSyncWarning timeSyncWarning, randomSyncWarning;

#endif
