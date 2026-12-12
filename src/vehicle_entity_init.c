#include "tracked_sound.h"
#include "entity_dispatch.h"
#include "psyq_memory.h"
#include "actor_update.h"
#include "asset_slot.h"
#include "entity_storage.h"
#include "battle_state.h"
#include "battle_vehicle.h"
#include "vehicle_render.h"
#include "vehicle_weapons.h"

#include "entity_spawn_args.h"

extern DriveSettings defaultDriveSettings;
s32 vehicleEnergyNeedsInit = 1;
extern s32 maxTurboEnergyByDifficulty[], maxSpecialEnergyByDifficulty[];
extern void initializeVehiclePhysics(VehicleVitals *vehicle, const s16 *position, const s16 *orientation);
extern ContactProjectionLimit *setupVehicleContacts(VehicleVitals *vehicle, s32 rebuild);

/* The two calibration endpoints are bytes 1 and 2 of a channel. */
#define CONTROL_PROFILE(slot) (gBattleState.participants[viewport].settings.bindings[slot])
#define CHANNEL_SCALE(range, channel) ((range) / ((channel)[2] - (channel)[1]))

static inline void initializeControllerScales(VehicleVitals *vehicle) {
    s32 viewport = vehicle->viewport;
    vehicle->controls.controllerScale[0] = CHANNEL_SCALE(0x10000, CONTROL_PROFILE(1).channels[0]);
    vehicle->controls.controllerScale[1] = CHANNEL_SCALE(0x10000, CONTROL_PROFILE(2).channels[2]);
    vehicle->controls.controllerScale[2] = CHANNEL_SCALE(0xF000, CONTROL_PROFILE(1).channels[(s16)CONTROL_PROFILE(1).reserved0 != 1 ? 1 : 2]);
    vehicle->controls.controllerScale[3] = CHANNEL_SCALE(0xF000, CONTROL_PROFILE(2).channels[0]);
    vehicle->controls.controllerScale[4] = CHANNEL_SCALE(0xF000, CONTROL_PROFILE(2).channels[1]);
    vehicle->controls.controllerScale[5] = CHANNEL_SCALE(0xF000, CONTROL_PROFILE(1).channels[(s16)CONTROL_PROFILE(1).reserved0 != 1 ? 2 : 1]);
    vehicle->controls.controllerScale[6] = CHANNEL_SCALE(0xF000, CONTROL_PROFILE(2).channels[0]);
    vehicle->controls.controllerScale[7] = CHANNEL_SCALE(0xF000, CONTROL_PROFILE(2).channels[1]);
}

#undef CHANNEL_SCALE
#undef CONTROL_PROFILE

s32 initializeVehicleEntity(RenderVehicle *instance, void *arguments) {
    s32 character, playerIndex, viewport, mode;
    const s16 *position, *orientation;

    if (vehicleEnergyNeedsInit) {
        vehicleEnergyNeedsInit = 0;
        maxTurboEnergyByDifficulty[0] = 0x1000;
        maxTurboEnergyByDifficulty[1] = 0x1000;
        maxTurboEnergyByDifficulty[2] = 0x1000;
        maxSpecialEnergyByDifficulty[0] = 0x1000;
        maxSpecialEnergyByDifficulty[1] = 0x1000;
        maxSpecialEnergyByDifficulty[2] = 0x1000;
    }

    character = NEXT_SPAWN_ARG(arguments, s32);
    playerIndex = NEXT_SPAWN_ARG(arguments, s32);
    viewport = NEXT_SPAWN_ARG(arguments, s32);
    mode = NEXT_SPAWN_ARG(arguments, s32);
    position = NEXT_SPAWN_ARG(arguments, const s16 *);
    orientation = NEXT_SPAWN_ARG(arguments, const s16 *);

    memset(instance, 0, sizeof(*instance));
    instance->base.playerIndex = playerIndex;
    instance->base.viewport = viewport;
    instance->base.character = character;
    instance->base.driveSettings = (DriveSettings *)getAssetSection(character, CAR_DRIVE_SETTINGS);
    if (!instance->base.driveSettings)
        instance->base.driveSettings = &defaultDriveSettings;

    instance->base.controls.brakeInput = 15;
    instance->base.controls.gearIndex = VEHICLE_GEAR_FIRST;
    instance->base.controls.specialAction = -1;
    instance->base.controls.fieldF88 = 0x41;
    instance->base.controls.axisSourceFlags = 0xC0;
    instance->base.controls.selectedWeapon = 15;
    instance->base.controls.steeringInput = 0;
    instance->base.controls.throttleInput = 0;
    instance->base.controls.machineGunTriggerHeld = 0;
    instance->base.controls.weaponFireRequested = 0;
    instance->base.controls.turboActive = 0;
    instance->base.controls.rearBrakeHeld = 0;
    instance->machineGunSide = 0;
    instance->machineGunCooldown = 0;

    instance->base.turboEnergy = instance->base.maxTurboEnergy = maxTurboEnergyByDifficulty[gBattleState.difficulty];
    instance->base.specialEnergy = instance->base.maxSpecialEnergy = maxSpecialEnergyByDifficulty[gBattleState.difficulty];
    instance->base.health = instance->base.maxHealth =
        instance->base.driveSettings->initialHealth[mode][gBattleState.difficulty];

    if (mode == 1)
        initializeControllerScales(&instance->base);
    initializeVehiclePhysics(&instance->base, position, orientation);
    initializeActorControl((ActorUpdate *)instance, mode);
    loadVehicleModel((RenderVehicle *)instance);
    setupVehicleContacts(&instance->base, 0);
    initializeVehicleWeapons((VehicleArsenal *)instance);
    {
        s16 *world = entityHeaderFromPayload(instance)->position;
        s32 x = instance->base.pivot[0], y = instance->base.pivot[1], z = instance->base.pivot[2];
        entityHeaderFromPayload(instance)->position[0] = x;
        world[1] = y;
        world[2] = z;
    }
    instance->driveSound = (TrackedSound *)spawnEntity(ENTITY_TRACKED_SOUND, instance->base.driveSettings->driveSoundSample,
                                                       SOUND_WITH_OWNER, instance);
    registerBattleVehicle((BattleVehicle *)instance);
    return 1;
}

