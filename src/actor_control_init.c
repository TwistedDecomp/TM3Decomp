#include "game_random.h"
#include "cheat_codes.h"
#include "actor_update.h"
#include "heap_block.h"
#include "battle_state.h"
#include "navigation_map.h"
#include "vehicle_health.h"


static inline void setActionInterval(ActorUpdate *actor, s32 difficulty) {
    s32 scale = actor->driveSettings->baseActionInterval[difficulty] * activeMapSettings->actionIntervalScale;
    actor->actionInterval = scale / 4096;
    actor->alternateActionInterval = (actor->actionInterval * 4096) / activeMapSettings->alternateIntervalDivisor;
}

/* Called at the end of each difficulty case. Retail holds one merged copy,
 * but its register use shows the compiler saw one per case. */
static inline void startPathCountdown(ActorUpdate *actor) {
    actor->pathCountdown = nextGameRandom() % 300 / 4 + actor->pathInterval;
}

static inline void initializeActionTimers(ActorUpdate *actor, s32 difficulty, s16 turboDelayRange,
                                          s16 jumpRange, s16 invisibilityRange) {
    setActionInterval(actor, difficulty);
    actor->turboDelayRange = turboDelayRange;
    actor->jumpRange = jumpRange;
    actor->jumpCountdown = nextGameRandom() % actor->jumpRange;
    actor->invisibilityRange = invisibilityRange;
    actor->invisibilityCountdown = nextGameRandom() % actor->invisibilityRange + 225;
    actor->pathInterval = activeMapSettings->pathInterval[difficulty];
    startPathCountdown(actor);
}

static inline void setActorControlMode(ActorUpdate *actor, s32 mode) {
    if (mode != 1) {
        if (mode == 0 || mode == 2)
            goto automatic;
        return;
    }
    actor->updateControl = updateVehicleInput;
    return;
automatic:
    actor->updateControl = actorNavigationLoaded ? updateActorState : applyFallbackDrivingInput;
}

void initializeActorControl(ActorUpdate *actor, s32 mode) {
    s32 phase;
    s32 i;
    s32 weightSum;
    NavigationRegion *region;
    NavigationCell *cell;

    setActorControlMode(actor, mode);
    actor->damageByPlayer =
        allocateHeapBlock(gBattleState.rosterCount * sizeof(*actor->damageByPlayer));
    actor->targetEntries =
        allocateHeapBlock(gBattleState.rosterCount * sizeof(*actor->targetEntries));
    actor->mode = mode;

    phase = ((VehicleVitals *)actor)->playerIndex % 4;
    actor->phase = phase;
    actor->activePhase = phase;
    actor->recoveryTimer = ACTOR_RECOVERY_TIMER_MAX;
    actor->recoveryPhase = 0;
    actor->predictedPosition[0] = 0;
    actor->predictedPosition[1] = 0;
    actor->predictedTravel = 0;
    actor->pathSpeed = 0x3E8;
    actor->lookAheadDistance = 0x3E8;
    actor->mapPosition.point.x = actor->worldPosition[0];
    actor->mapPosition.point.z = actor->worldPosition[2];

    region = findNavigationRegion(0);
    actor->region = region;
    cell = region->cells;
    actor->nextNode = 0;
    actor->node = -1;
    actor->previousNode = -1;
    actor->actionCountdown = 0;
    actor->remoteBombCountdown = -1;
    actor->turboDelay = -1;
    actor->jumpNodeHandled = 0;
    actor->turboNodeHandled = 0;
    actor->turboFrames = -1;
    actor->cell = cell;

    for (i = 0; i < gBattleState.rosterCount; i++) {
        actor->damageByPlayer[i] = 0;
    }

    weightSum = 0;
    actor->pursuitTarget = 0;
    actor->pursuitContact = 0;
    actor->targetList = 0;
    actor->pursuerCount = 0;

    for (i = 0; i < AI_TARGET_GROUPS; ++i) {

        s32 product = (s32)((u32)actor->driveSettings->actionWeights[i].weight *
                            activeMapSettings->actionWeights[i].weight);
        s32 total = 0;
        s32 j;

        actor->actionWeights[i].weight = product / 100;
        weightSum = (s32)((u32)weightSum + actor->actionWeights[i].weight);
        for (j = 0; j < AI_ACTION_CHOICES; ++j) {
            actor->actionWeights[i].actions[j] = actor->driveSettings->actionWeights[i].actions[j] *
                                                 activeMapSettings->actionWeights[i].actions[j] / 100;
            total += actor->actionWeights[i].actions[j];
        }
        for (j = 0; j < AI_ACTION_CHOICES; ++j)
            actor->actionWeights[i].actions[j] = actor->actionWeights[i].actions[j] * 100 / total;
    }

    for (i = 0; i < AI_TARGET_GROUPS; ++i) {
        s32 numerator = (s32)((u32)actor->actionWeights[i].weight * 100);
        actor->actionWeights[i].weight = numerator / weightSum;
    }

    actor->behavior = ACTOR_SEEK_TARGET;
    actor->savedState = 0;
    actor->state = pursueActorOwner;
    actor->healthFraction = actorHealthFraction(actor);

    switch (gBattleState.difficulty) {
    case 0:
        if (gBattleState.eliminationMode == 0) {
            actor->pickupHealthThreshold = activeMapSettings->pickupHealthThreshold[0];
            actor->pursuerLimit = activeMapSettings->pursuitLimits[0].limit;
        } else {
            actor->pickupHealthThreshold = 0;
            actor->pursuerLimit = 1;
        }
        setActionInterval(actor, 0);
        actor->turboDelayRange = 22;
        actor->jumpRange = -1;
        actor->invisibilityRange = -1;
        actor->pathInterval = activeMapSettings->pathInterval[0];
        startPathCountdown(actor);

        break;
    case 1:
        if (gBattleState.eliminationMode == 0) {
            actor->pickupHealthThreshold = activeMapSettings->pickupHealthThreshold[1];
            actor->pursuerLimit = activeMapSettings->pursuitLimits[1].limit;
        } else {
            actor->pickupHealthThreshold = 0x333;
            actor->pursuerLimit = 1;
        }
        initializeActionTimers(actor, 1, 15, 225, 675);

        break;
    default:
        if (gBattleState.eliminationMode == 0) {
            actor->pickupHealthThreshold = activeMapSettings->pickupHealthThreshold[2];
            actor->pursuerLimit = activeMapSettings->pursuitLimits[2].limit;
        } else {
            actor->pickupHealthThreshold = 0x4CD;
            actor->pursuerLimit = 2;
        }
        initializeActionTimers(actor, 2, 4, 150, 337);
        break;
    }

    if (isCheatEnabled(CHEAT_EIGHT_PURSUERS))
        actor->pursuerLimit = 8;
}
