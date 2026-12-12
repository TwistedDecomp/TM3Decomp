#include "octagonal_distance.h"
#include "game_random.h"
#include "actor_update.h"
#include "vehicle_projectile.h"
#include "vehicle_weapons.h"


/* Each qualifying target adds weight, even when another already marked its row. */
#define ADD_TARGET_WEIGHT(actor, target, group, eligible, total) { \
    if ((target)->distance < (actor)->driveSettings->targetDistances[0]) { \
        (eligible)[(group)] = 1; \
        (total) += (u32)(actor)->actionWeights[(group)].weight; \
    } else if ((target)->distance < (actor)->driveSettings->targetDistances[1]) { \
        (eligible)[(group) + 1] = 1; \
        (total) += (u32)(actor)->actionWeights[(group) + 1].weight; \
    } else if ((target)->distance < (actor)->driveSettings->targetDistances[2]) { \
        (eligible)[(group) + 2] = 1; \
        (total) += (u32)(actor)->actionWeights[(group) + 2].weight; \
    } \
}

#define FIRE_WEAPON(actor, group) \
    if ((group) < AI_NARROW_REAR) \
        (actor)->controls.weaponFireRequested = 1; \
    else \
        (actor)->controls.specialAction = ACTION_REAR_ATTACK;

/*
 * Evaluate nearby targets across four angular sectors and three distance bands,
 * trigger machine-gun fire, jump/invisibility or deployed-weapon detonation,
 * and on action-timer expiry roll a weighted sector and weapon action.
 */
void selectVehicleCombatAction(ActorUpdate *actor) {
    u8 eligible[AI_TARGET_GROUPS];
    s32 i;
    s32 total;
    ActorTarget *target;
    ActorUpdate *pursuitTarget;
    s32 roll;
    s32 cumulativeWeight;
    s32 selectedGroup;
    s32 selectedAction;
    s32 actionRoll;

    for (i = AI_TARGET_GROUPS - 1; i >= 0; i--) {
        eligible[i] = 0;
    }

    total = 0;
    for (target = actor->targetList; target; target = target->next) {
        if (-actor->driveSettings->targetAngles[0] < target->bearing &&
            target->bearing < actor->driveSettings->targetAngles[0])
            ADD_TARGET_WEIGHT(actor, target, AI_NARROW_FRONT, eligible, total)
        else if (-actor->driveSettings->targetAngles[1] < target->bearing &&
                 target->bearing < actor->driveSettings->targetAngles[1])
            ADD_TARGET_WEIGHT(actor, target, AI_WIDE_FRONT, eligible, total)
        else if (actor->driveSettings->targetAngles[2] < target->bearing ||
                 target->bearing < -actor->driveSettings->targetAngles[2])
            ADD_TARGET_WEIGHT(actor, target, AI_NARROW_REAR, eligible, total)
        else if (actor->driveSettings->targetAngles[3] < target->bearing ||
                 target->bearing < -actor->driveSettings->targetAngles[3])
            ADD_TARGET_WEIGHT(actor, target, AI_WIDE_REAR, eligible, total)
    }

    if (eligible[0] || eligible[1]) {
        actor->controls.machineGunTriggerHeld = 1;
    } else {
        actor->controls.machineGunTriggerHeld = 0;
    }

    if (eligible[0] || eligible[1] || eligible[2] || eligible[6] || eligible[7] || eligible[8]) {
        if (actor->jumpRange >= 0) {
            if (--actor->jumpCountdown < 0) {
                actor->controls.specialAction = ACTION_JUMP;
                actor->jumpCountdown = nextGameRandom() % actor->jumpRange;
                return;
            }
        }
        if (actor->invisibilityRange >= 0) {
            if (--actor->invisibilityCountdown < 0) {
                actor->controls.specialAction = ACTION_INVISIBILITY;
                actor->invisibilityCountdown = (nextGameRandom() % actor->invisibilityRange) + 225;
                return;
            }
        }
    }

    if (actor->weapons[WEAPON_SLOT_REMOTE].active) {
        s32 countdown = actor->remoteBombCountdown;
        if (countdown >= 0) {
            s32 dx = actor->remoteBombPosition.x - actor->mapPosition.point.x;
            s32 dz = actor->remoteBombPosition.z - actor->mapPosition.point.z;

            if (countdown == 0) {
                if (approximateDistance2D(dx, dz) > actor->driveSettings->proximity[0].activationDistance) {
                    actor->controls.selectedWeapon = WEAPON_SLOT_REMOTE;
                    actor->controls.weaponFireRequested = 1;
                    actor->remoteBombCountdown = -1;
                    return;
                }
            } else {
                actor->remoteBombCountdown--;
                if (approximateDistance2D(dx, dz) > actor->driveSettings->proximity[0].activationDistance &&
                    hasNearbyActorInRegion(actor, actor->remoteBombRegion, &actor->remoteBombPosition,
                                  actor->driveSettings->proximity[0].targetRadius)) {
                    actor->controls.selectedWeapon = WEAPON_SLOT_REMOTE;
                    actor->controls.weaponFireRequested = 1;
                    actor->remoteBombCountdown = -1;
                    return;
                }
            }
        }
    } else {
        actor->remoteBombCountdown = -1;
    }

    if (actor->weapons[WEAPON_SLOT_RAIN].active) {
        NavigationPoint position;
        position.x = ((VehicleEffect *)actor->weapons[WEAPON_SLOT_RAIN].active)->current.x;
        position.z = ((VehicleEffect *)actor->weapons[WEAPON_SLOT_RAIN].active)->current.z;
        if (approximateDistance2D(position.x - actor->mapPosition.point.x,
                          position.z - actor->mapPosition.point.z) >
                actor->driveSettings->proximity[1].activationDistance &&
            hasNearbyActorInRegion(actor, actor->region, &position,
                          actor->driveSettings->proximity[1].targetRadius)) {
            actor->controls.selectedWeapon = WEAPON_SLOT_RAIN;
            actor->controls.weaponFireRequested = 1;
            return;
        }
    }
    if (actor->weapons[WEAPON_SLOT_SPECIAL].active && actor->character == 11) {
        NavigationPoint position;
        position.x = ((VehicleEffect *)actor->weapons[WEAPON_SLOT_SPECIAL].active)->current.x;
        position.z = ((VehicleEffect *)actor->weapons[WEAPON_SLOT_SPECIAL].active)->current.z;
        if (approximateDistance2D(position.x - actor->mapPosition.point.x,
                          position.z - actor->mapPosition.point.z) >
                actor->driveSettings->proximity[2].activationDistance &&
            hasNearbyActorInRegion(actor, actor->region, &position,
                          actor->driveSettings->proximity[2].targetRadius)) {
            actor->controls.selectedWeapon = WEAPON_SLOT_SPECIAL;
            actor->controls.weaponFireRequested = 1;
            return;
        }
    }

    if (--actor->actionCountdown >= 0) {
        return;
    }

    pursuitTarget = actor->pursuitTarget;
    if (pursuitTarget != 0 && (u8)pursuitTarget->mode < 2) {
        actor->actionCountdown = actor->actionInterval;
    } else {
        actor->actionCountdown = actor->alternateActionInterval;
    }

    if (total <= 0) {
        return;
    }

    cumulativeWeight = 0;
    selectedGroup = 0;
    /* Rolls start at zero; both scans include the cumulative endpoint. */
    roll = nextGameRandom() % total;
    for (i = AI_TARGET_GROUPS - 1; i >= 0; i--) {
        if (eligible[i] != 0) {
            cumulativeWeight += (u32)actor->actionWeights[i].weight;
            if (cumulativeWeight >= roll) {
                selectedGroup = i;
                break;
            }
        }
    }

    cumulativeWeight = 0;
    selectedAction = 0;
    actionRoll = nextGameRandom() % 100;
    for (i = AI_ACTION_CHOICES - 1; i >= 0; i--) {
        cumulativeWeight += actor->actionWeights[selectedGroup].actions[i];
        if (cumulativeWeight >= actionRoll) {
            selectedAction = i;
            break;
        }
    }

    switch (selectedAction) {
    case WEAPON_SLOT_FIRE:
        actor->controls.selectedWeapon = WEAPON_SLOT_FIRE;
        FIRE_WEAPON(actor, selectedGroup);
        break;
    case WEAPON_SLOT_HOMING:
        actor->controls.selectedWeapon = WEAPON_SLOT_HOMING;
        FIRE_WEAPON(actor, selectedGroup);
        break;
    case WEAPON_SLOT_POWER:
        actor->controls.selectedWeapon = WEAPON_SLOT_POWER;
        FIRE_WEAPON(actor, selectedGroup);
        break;
    case WEAPON_SLOT_FREEZE:
        actor->controls.selectedWeapon = WEAPON_SLOT_FREEZE;
        FIRE_WEAPON(actor, selectedGroup);
        break;
    case WEAPON_SLOT_NAPALM:
        actor->controls.selectedWeapon = WEAPON_SLOT_NAPALM;
        FIRE_WEAPON(actor, selectedGroup);
        break;
    case WEAPON_SLOT_REMOTE:
        if (actor->weapons[WEAPON_SLOT_REMOTE].active != 0) {
            return;
        }
        actor->controls.selectedWeapon = WEAPON_SLOT_REMOTE;
        actor->controls.weaponFireRequested = 1;
        actor->remoteBombCountdown = 0x4B;
        actor->remoteBombPosition = actor->mapPosition.point;
        actor->remoteBombRegion = actor->region;
        break;
    case 6: /* The second napalm choice also selects slot 4. */
        actor->controls.selectedWeapon = WEAPON_SLOT_NAPALM;
        FIRE_WEAPON(actor, selectedGroup);
        break;
    case WEAPON_SLOT_SPEED:
        actor->controls.selectedWeapon = WEAPON_SLOT_SPEED;
        FIRE_WEAPON(actor, selectedGroup);
        break;
    case WEAPON_SLOT_RAIN:
        if (actor->weapons[WEAPON_SLOT_RAIN].active != 0) {
            return;
        }
        actor->controls.selectedWeapon = WEAPON_SLOT_RAIN;
        FIRE_WEAPON(actor, selectedGroup);
        break;
    case WEAPON_SLOT_MORTAR:
        actor->controls.selectedWeapon = WEAPON_SLOT_MORTAR;
        FIRE_WEAPON(actor, selectedGroup);
        break;
    case WEAPON_SLOT_SPECIAL:
        if (actor->character == 0xB && actor->weapons[WEAPON_SLOT_SPECIAL].active != 0) {
            return;
        }
        actor->controls.selectedWeapon = WEAPON_SLOT_SPECIAL;
        FIRE_WEAPON(actor, selectedGroup);
        break;
    }
}
