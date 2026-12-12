#ifndef TM3_ACTOR_UPDATE_H
#define TM3_ACTOR_UPDATE_H

#include "navigation_point.h"
#include "vehicle_health.h"
#include "weapon_slot.h"

typedef struct ActorUpdate ActorUpdate;
typedef void (*StateAddress)(void);
typedef StateAddress (*ActorState)(ActorUpdate *actor);

enum {
    ACTOR_RECOVERY_TRAVEL = 200,
    ACTOR_RECOVERY_TIMER_MAX = 40,
    ACTOR_RECOVERY_STEP_TICKS = 10,
    ACTOR_RECOVERY_PHASE_COUNT = 8
};

enum { STEERING_INPUT, THROTTLE_INPUT, BRAKE_INPUT, ACTOR_DRIVE_AXES };

enum {
    ACTOR_SEEK_TARGET = 1, ACTOR_SEEK_HEALTH = 2, ACTOR_TRACK_TARGET_NODE = 3,
    ACTOR_ROAM = 4, ACTOR_TIMED_ROAM = 5
};

typedef struct ActorTarget {
    ActorUpdate *actor;
    s16 distance, bearing, targetFacingAngle;
    struct ActorTarget *next;
} ActorTarget;

struct ActorUpdate {
    u8 pad0[0x40];
    s32 invisibilityFrames;
    u8 pad44[0x604 - 0x44];
    s16 headingX;
    u8 pad606[0x610 - 0x606];
    s16 headingZ;
    u8 pad612[2];
    s32 worldPosition[3];
    u8 pad620[0xCF4 - 0x620];
    void (*updateControl)(ActorUpdate *actor);
    ActorState state;
    ActorState savedState;
    s8 mode, behavior;
    s8 requestedInput[ACTOR_DRIVE_AXES];
    u8 padD05;
    s16 phase, activePhase;
    s16 reverseFrames;
    s16 recoveryTimer, recoveryPhase;
    s16 healthFraction, fieldD12;
    union {
        s16 components[2];
        NavigationPoint point;
    } mapPosition;
    s16 predictedPosition[2];
    s16 probeDelta[3][2];
    s16 movementDirection[2];
    s16 probeIntersection[2];
    s16 targetDelta[2];
    s16 nodeDirection[2], nodeDistance;
    s16 node, previousNode, nextNode;
    s16 predictedTravel; /* Length of the predicted horizontal displacement. */
    u8 pathLength, pathIndex;
    struct NavigationRegion *region;
    struct NavigationCell *cell;
    u8 jumpNodeHandled, turboNodeHandled;
    s16 turboFrames;
    s16 actionInterval, alternateActionInterval, actionCountdown;
    s16 remoteBombCountdown;
    s16 turboDelayRange, turboDelay;
    s16 jumpRange, jumpCountdown;
    s16 invisibilityRange, invisibilityCountdown;
    u16 pathInterval;
    s16 pathCountdown;
    NavigationPoint remoteBombPosition;
    struct NavigationRegion *remoteBombRegion;
    s32 *damageByPlayer;
    VehicleActionWeights actionWeights[AI_TARGET_GROUPS];
    ActorUpdate *pursuitTarget;
    ActorTarget *pursuitContact;
    ActorTarget *targetList, *targetEntries;
    u8 pursuerCount, pursuerLimit;
    s16 pursuitNode;
    s16 pathSpeedScale, pathSpeed, initialAdjustmentLevel, lookAheadDistance;
    s16 fieldE80;
    u8 speedAdjustmentActive, fieldE83;
    s16 path[NAV_PATH_CAPACITY];
    s16 pickupHealthThreshold, selectedPickupIndex;
    u8 padF50[8];
    s32 character;
    VehicleControl controls;
    DriveSettings *driveSettings;
    u8 padFCC[0xFFC - 0xFCC];
    s32 health, maxHealth;
    s32 frozenFrames;
    u8 reserved1008[0x10];
    WeaponSlot weapons[WEAPON_SLOT_COUNT];
};

/* The AI compares truncated Q12 fractions for both the driver and its target. */
static inline s32 actorHealthFraction(const ActorUpdate *actor) {
    return (s32)((u32)actor->health << 12) / actor->maxHealth;
}

void updateVehicleInput(ActorUpdate *actor);
void reassignRemainingActorPhases(ActorUpdate *removed);
void releaseActorControlResources(ActorUpdate *actor);
void initializeActorControl(ActorUpdate *actor, s32 mode);
void applyFallbackDrivingInput(ActorUpdate *actor);
void updateActorState(ActorUpdate *actor);
/* Preserve the two linked symbols used by effect refresh and the AI phase. */
void scheduleActorTurbo(ActorUpdate *actor);
void tickActorTurboDelay(ActorUpdate *actor);
s32 selectActorNavigationNode(ActorUpdate *actor, s32 previousNode);
void adjustActorSpeedControls(ActorUpdate *actor, s32 requested);
void updateActorControls(ActorUpdate *actor);
void updateActorNavigation(ActorUpdate *actor);
void refreshActorPathAfterRelocation(ActorUpdate *actor);
void buildActorTargetList(ActorUpdate *actor);
void selectVehicleCombatAction(ActorUpdate *actor);
void handleActorNavigationTrigger(ActorUpdate *actor);
s32 hasNearbyActorInRegion(ActorUpdate *actor, struct NavigationRegion *region,
                  const NavigationPoint *position, s32 radius);
ActorUpdate *chooseEligibleActorOwner(void);
s32 chooseActorBehaviorPath(ActorUpdate *actor);
StateAddress updateActorPickupBehavior(ActorUpdate *actor);
s32 setActorPickupPath(ActorUpdate *actor);
s32 setActorPathToNode(ActorUpdate *actor, s16 targetNode);
s32 setActorRoamingPath(ActorUpdate *actor, s16 length);
void considerDamageSourceAsTarget(ActorUpdate *actor, ActorUpdate *source, s32 damage);
void setActorOwner(ActorUpdate *actor, ActorUpdate *newTarget, ActorTarget *data);
StateAddress selectStalledRecoveryState(ActorUpdate *actor);
StateAddress selectOffPathRecoveryState(ActorUpdate *actor);
StateAddress steerActorOffPath(ActorUpdate *actor);
StateAddress pursueActorOwner(ActorUpdate *actor);
StateAddress evadeActorOwner(ActorUpdate *actor);
StateAddress stepActorRecoverySequence(ActorUpdate *actor);

#endif
