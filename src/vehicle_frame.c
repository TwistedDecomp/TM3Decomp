#include "game_random.h"
#include "entity_spawn.h"
#include "entity_storage.h"
#include "rounded_multiply.h"
#include "actor_update.h"
#include "tracked_sound.h"
#include "vehicle_render.h"
#include "entity_dispatch.h"
#include "vehicle_weapons.h"
#include "vehicle_drill.h"
#include "map_effect.h"
#include "map_quad.h"
#include "heap_block.h"
#include "vehicle_lunge.h"
#include "vehicle_collision_history.h"
#include "hud_message_queue.h"

extern void triggerPlayerRumble(s32 viewport, s32 preset);

extern const char vehicleFallDeathText[];    // "FELL TO DEATH"
extern const char meltedDeathText[];    // "MELTED TO DEATH"
extern const char emptyInventoryText[];    // "EMPTY INVENTORY"
extern const char weaponDoesNotFireText[];    // "WEAPON DOESN'T FIRE"
extern const char noneInInventoryText[];    // "NONE IN INVENTORY"
extern const char burnedDeathText[];    // "BURNED TO DEATH"
extern char vehicleActionFormat[];    // "%s!"

static inline void copyVehiclePivot(EntityHeader *header, VehicleVitals *vehicle) {
    s32 x = vehicle->pivot[0], y = vehicle->pivot[1], z = vehicle->pivot[2];
    s16 *position = header->position;

    position[0] = x;
    position[1] = y;
    position[2] = z;
}

static inline void updateVehicleLunge(LungingVehicle *attacker) {
    s32 ticks = attacker->ticksRemaining;
    if (ticks > 0) {
        attacker->vehicle.controls.weaponFireRequested = 0;
        attacker->ticksRemaining = ticks - 1;
    } else {
        LungeHit *hit = attacker->hits;
        if (hit) {
            do {
                LungeHit *next = hit->next;
                freeHeapBlock(hit);
                hit = next;
            } while (hit);
            attacker->hits = 0;
        }
    }
}

static inline void updateSelectedWeapon(VehicleArsenal *arsenal) {
    if (arsenal->slots[arsenal->controls.selectedWeapon].cooldown > 0 && !hasActiveDetonableWeapon(arsenal)) {
        arsenal->slots[arsenal->controls.selectedWeapon].cooldown--;
    } else if (arsenal->controls.weaponFireRequested != 0) {
        if (arsenal->slots[arsenal->controls.selectedWeapon].handler != 0) {
            if (arsenal->mode == 1 && !arsenal->slots[arsenal->controls.selectedWeapon].ammo) {
                queueHudMessage(arsenal->player, emptyInventoryText);
            } else {
                fireSelectedWeapon(arsenal, 0);
            }
            arsenal->controls.weaponFireRequested = 0;
        }
    }
}

static inline void trimWheelTrails(VehicleVitals *vehicle) {
    if (vehicle->trailCount > 32) {
        do {
            MapQuad *oldest = vehicle->trailHead;
            MapQuad *next = oldest->next;
            requestEntityRemoval(oldest);
            vehicle->trailCount--;
            vehicle->trailHead = next;
        } while (vehicle->trailCount > 32);
    }
}

void updateVehicleFrame(RenderVehicle *vehicle) {
    s32 i;
    s32 idx;
    s32 gunContact;
    DriveSettings *settings;
    EffectPosition spawnPosition;
    EffectPosition forward;

    updateActorControls((ActorUpdate *)vehicle);

    if (vehicle->base.frozenFrames != 0) {
        vehicle->base.frozenFrames = (u32)vehicle->base.frozenFrames - 1;
        vehicle->base.controls.brakeInput = 0xF;
        vehicle->base.controls.steeringInput = 0;
        vehicle->base.controls.throttleInput = 0;
        vehicle->base.controls.machineGunTriggerHeld = 0;
        vehicle->base.controls.weaponFireRequested = 0;
        vehicle->base.controls.turboActive = 0;
        vehicle->base.controls.rearBrakeHeld = 0;
        vehicle->base.controls.specialAction = -1;
        vehicle->base.wheels[0].spinAngle = 0;
        vehicle->base.wheels[1].spinAngle = 0;
        vehicle->base.wheels[3].spinAngle = 0;
        vehicle->base.wheels[2].spinAngle = 0;
    }

    if (vehicle->base.invisibilityFrames != 0) {
        vehicle->base.invisibilityFrames = (u32)vehicle->base.invisibilityFrames - 1;
    }

    if (vehicle->base.controls.specialAction != -1) {
        queueHudMessage(vehicle->base.viewport, vehicleActionFormat,
                      vehicleSpecialActions[vehicle->base.controls.specialAction].name);
    }

    updateVehicleContactRecovery(&vehicle->base);

    for (i = 0; i < 8; i++) {
        if (vehicle->base.contacts[i].hasContact) {
            s32 surfaceKind = mapMaterials[vehicle->base.contacts[i].surface].surfaceKind;
            if (surfaceKind == 7) {
                // FELL TO DEATH
                applyVehicleDamage(&vehicle->base, 0, vehicle->base.health, 0, vehicleFallDeathText);
                goto done;
            }
            if (surfaceKind == 8) {
                // MELTED TO DEATH
                applyVehicleDamage(&vehicle->base, 0, 3, 0, meltedDeathText);
                goto switch_state;
            }
        }
    }

switch_state:
    if ((u32)vehicle->base.character < 0xC) {
        switch (vehicle->base.character) {
        case 0:
            updateVehicleDrill((DrillVehicle *)vehicle);
            break;
        case 1:
            vehicle->partAnimation.rotationAngle = vehicle->base.wheels[0].steeringAngle;
            break;
        case 3:
        case 5:
            vehicle->partAnimation.rotationAngle = vehicle->base.wheels[0].steeringAngle * 2;
            break;
        case 6:
            updateVehicleLunge((LungingVehicle *)vehicle);
            break;
        case 8:
            vehicle->partAnimation.outlaw.ticks = (u32)vehicle->partAnimation.outlaw.ticks - 1;
            if (vehicle->partAnimation.outlaw.ticks <= 0) {
                vehicle->partAnimation.outlaw.ticks = 3;
                vehicle->partAnimation.outlaw.selection = (u32)vehicle->partAnimation.outlaw.selection + 1;
                if (vehicle->partAnimation.outlaw.selection >= 2) {
                    vehicle->partAnimation.outlaw.selection = 0;
                }
            }
            break;
        case 11:
            vehicle->partAnimation.sweetTooth.rotationAngle = ((u32)vehicle->partAnimation.sweetTooth.rotationAngle + 0x11) & 0xFFF;
            vehicle->partAnimation.sweetTooth.ticks = (u32)vehicle->partAnimation.sweetTooth.ticks - 1;
            if (vehicle->partAnimation.sweetTooth.ticks <= 0) {
                vehicle->partAnimation.sweetTooth.ticks = 3;
                vehicle->partAnimation.sweetTooth.selection = (u32)vehicle->partAnimation.sweetTooth.selection + 1;
                if (vehicle->partAnimation.sweetTooth.selection >= 2) {
                    vehicle->partAnimation.sweetTooth.selection = 0;
                }
            }
            break;
        default:
            break;
        }
    }

    if (vehicle->base.controls.turboActive && vehicle->base.turboEnergy > 0) {
        s32 *origin = vehicle->base.transform.t;
        setEffectPosition(&spawnPosition, origin[0], origin[1], origin[2]);
        spawnBurstParticle(&spawnPosition.x, 2, 0x64, 0, 0, BURST_SILENT);
    }

    // Alternate firing sides while the trigger is held.
    vehicle->muzzleFlash.visible = 0;
    if (vehicle->base.controls.machineGunTriggerHeld == 0) {
        vehicle->machineGunCooldown = 0;
        goto afterMachineGuns;
    }
    if (vehicle->machineGunCooldown > 0) {
        vehicle->machineGunCooldown = (u16)vehicle->machineGunCooldown - 1;
        goto afterMachineGuns;
    }
    vehicle->muzzleFlash.visible = 1;
    if (vehicle->machineGunSide == 0) {
        gunContact = 7;
        getVehicleWeaponMountPosition((u8 *)vehicle, WEAPON_MOUNT_LEFT, &vehicle->muzzleFlash.position);
        vehicle->machineGunSide = 1;
    } else {
        gunContact = 6;
        getVehicleWeaponMountPosition((u8 *)vehicle, WEAPON_MOUNT_RIGHT, &vehicle->muzzleFlash.position);
        vehicle->machineGunSide = 0;
    }
    {
        s32 *velocity = vehicle->base.contacts[gunContact].velocity;
        s32 projection;
        TrackedSound *sound;
        vehicle->machineGunCooldown = 3;
        {
            EffectPosition *direction = &forward;
            s32 x = vehicle->base.transform.m[2], y = vehicle->base.transform.m[5], z = vehicle->base.transform.m[8];
            direction->x = x;
            direction->y = y;
            direction->z = z;
        }
        projection = dotVec32By16(velocity, &forward.x);
        spawnEntity(ENTITY_BULLET, vehicle, &vehicle->muzzleFlash.position, &forward.x, ((s32)((u32)projection + 0x800) >> 12) + 0x1800);
        sound = findTrackedSound(vehicle, 8);
        if (sound != 0) {
            requestEntityRemoval(sound);
        }
        spawnEntity(ENTITY_TRACKED_SOUND, 8, SOUND_WITH_OWNER | SOUND_WITH_POSITION |
                      SOUND_WITH_PITCH | SOUND_WITH_VOLUME, vehicle,
                      vehicle->muzzleFlash.position.x, vehicle->muzzleFlash.position.y, vehicle->muzzleFlash.position.z,
                      0x6F4, 0x84);
        if (vehicle->base.mode == 1) {
            triggerPlayerRumble(vehicle->base.viewport, 0);
        }
    }

afterMachineGuns:
    updateSelectedWeapon((VehicleArsenal *)vehicle);

    // Action 0 (jump) is handled during the vehicle contact update.
    idx = vehicle->base.controls.specialAction;
    if (idx != -1) {
        if (idx == ACTION_FREEZE) {
            spawnWeaponProjectile((u8 *)vehicle, WEAPON_SLOT_FREEZE, 0);
            idx = vehicle->base.controls.specialAction;
        }
        if (idx == ACTION_REAR_ATTACK) {
            VehicleArsenal *arsenal = (VehicleArsenal *)vehicle;
            if (arsenal->slots[arsenal->controls.selectedWeapon].handler == 0) {
                queueHudMessage(vehicle->base.viewport, weaponDoesNotFireText);  // WEAPON DOESN'T FIRE
            } else if (arsenal->slots[arsenal->controls.selectedWeapon].ammo == 0) {
                queueHudMessage(vehicle->base.viewport, noneInInventoryText);  // NONE IN INVENTORY
            } else {
                fireSelectedWeapon(arsenal, 1);
            }
        }
        if (vehicle->base.controls.specialAction == ACTION_INVISIBILITY) {
            vehicle->base.invisibilityFrames = 180;
        }
        vehicle->base.controls.specialAction = -1;
    }

    vehicle->base.specialEnergy = (u32)vehicle->base.specialEnergy + 2;
    if (vehicle->base.maxSpecialEnergy < vehicle->base.specialEnergy) {
        vehicle->base.specialEnergy = vehicle->base.maxSpecialEnergy;
    }

    if (!vehicle->base.burnActive) {
        vehicle->base.burnEffect = 0;
    } else {
        if (!applyVehicleDamage(&vehicle->base, 0, 5, 0, burnedDeathText))
            return;
        copyVehiclePivot(entityHeaderFromPayload(vehicle->base.burnEffect), &vehicle->base);
        vehicle->base.burnActive = 0;
    }

    updateSpecialWeaponRegen((VehicleArsenal *)vehicle);

    trimWheelTrails(&vehicle->base);
    if (((VehicleCollisionHistory *)vehicle)->collisions) {
        VehicleCollisionRecord **link = &((VehicleCollisionHistory *)vehicle)->collisions;
        do {
            VehicleCollisionRecord *record = *link;
            s32 frame = getBattleFrameNumber();
            if (record->lastContactFrame == frame) {
                link = &(*link)->next;
            } else {
                VehicleCollisionRecord *expired = *link;
                *link = expired->next;
                freeHeapBlock(expired);
            }
        } while (*link);
    }

    // Synchronize the entity position and update its tracked sound.
    copyVehiclePivot(entityHeaderFromPayload(vehicle), &vehicle->base);
    settings = vehicle->base.driveSettings;
    setTrackedSoundPitch(vehicle->driveSound,
                  settings->driveSoundBasePitch + ((s32)((u32)vehicle->base.shiftInput * settings->driveSoundPitchScale + 0x800) >> 12));
    settings = vehicle->base.driveSettings;
    setTrackedSoundVolume(vehicle->driveSound,
                  settings->driveSoundBaseVolume + ((s32)((u32)vehicle->base.shiftInput * settings->driveSoundVolumeScale + 0x800) >> 12));

done:
    return;
}
