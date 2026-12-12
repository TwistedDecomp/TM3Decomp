#ifndef TM3_VEHICLE_HEALTH_H
#define TM3_VEHICLE_HEALTH_H

#include "entity_spawn.h"
#include "contact_points.h"
#include "map_collision.h"
#include "map_settings.h"
#include "vehicle_controls.h"

/* Signed Q12 ratio and the speed-dependent torque term derived from its square. */
typedef struct {
    s32 ratio;
    s32 wheelSpeedCoefficient;
} VehicleGear;

typedef struct DriveSettings {
    u8 radarRed, radarGreen, radarBlue;
    s8 driveAxle;
    u16 bodyContactMass, wheelContactMass;
    s16 gearRatios[VEHICLE_GEAR_COUNT]; /* Signed Q12: reverse, disconnected, four forward ratios. */
    s32 baseTorque;
    s32 initialTorque;
    s32 wheelScale;
    s32 baseBrakeTorque;
    u8 reserved24[4];
    s32 brakeTorqueRange;
    s16 lowerBoundScale, widthAdjustment, lengthAdjustment;
    u16 driveSoundBasePitch;
    s16 driveSoundPitchScale;
    u8 driveSoundSample;
    u8 firstSoundSample;
    u16 driveSoundBaseVolume;
    s16 driveSoundVolumeScale;
    s16 collisionDamageDealtScale, collisionDamageReceivedScale;
    s16 surfaceAdjustment;
    s16 initialHealth[3][3];
    u8 throttle, reverseThrottle;
    s16 pathSpeed, predictionScale, diagonalReach, targetSearchRadius;
    u8 reserved5E[0x68 - 0x5E];
    s16 nearDistance, farDistance;
    u8 reserved6C[4];
    s16 baseActionInterval[3];
    u8 reserved76[2];
    s16 targetAngles[4];
    s16 targetDistances[3];
    s16 damageTargetThreshold;
    u8 reserved88[4];
    VehicleActionWeights actionWeights[AI_TARGET_GROUPS];
    struct {
        s16 activationDistance, targetRadius;
    } proximity[3];
    u8 reserved188[0x1A6 - 0x188];
    s16 turboScale;
} DriveSettings;

struct VehicleWheel {
    ContactPoint *contact;
    ModelPart *modelPart;
    struct MapQuad *trail;
    ModelPoint direction;
    u8 fallingSpriteCooldown;
    s8 suspensionOffset;
    s16 radius;
    s16 width;
    s32 gearSpeedRate;
    s32 gearSpeed;
    s32 torqueLimit;
    s32 torque;
    s32 angularVelocity;
    s16 spinAngle, steeringAngle;
    s32 torqueStepScale;
    s32 torqueStepScaleByGear[VEHICLE_GEAR_COUNT];
    u8 useWheelDirection;
    u8 driven;
    u8 movingSpriteCooldown, spriteCooldown;
};

typedef struct {
    ContactPoint *first, *second;
    s32 restLength;
    u8 useVehicleUp;
    u8 pad0D[3];
    ModelVertex direction;
} VehicleContactPair;

typedef struct {
    s32 minimum, maximum;
    ModelVertex *left, *right;
} ContactProjectionLimit;

typedef struct {
    MapVertex minimum, maximum;
    ModelVertex corners[8], size;
    MapCollisionFace faces[6];
} VehicleBounds;

void buildVehicleBoundsFaces(VehicleBounds *bounds);

struct RenderVehicle;
typedef Matrix *VehiclePartHandler(struct RenderVehicle *vehicle, s32 kind, ModelPart *part);

typedef struct {
    PartModel model;
    VehiclePartHandler *partMatrix;
    s32 geometryIndex;
    u32 renderShade, renderShadeAdjustment;
    s32 invisibilityFrames;
    struct VehicleWheel wheels[4];
    struct VehicleWheel *lastWheel;
    VehicleBounds scaledBounds, bounds;
    ModelVertex contactCenter;
    ModelVertex faceCenters[6];
    Matrix transform;
    s32 previousPosition[3];
    s32 pivot[3];
    ContactPoint contacts[8];
    ContactPoint *contactsEnd;
    VehicleContactPair pairs[28];
    VehicleContactPair *pairsEnd;
    ContactProjectionLimit projectionLimits[4];
    ContactProjectionLimit *projectionLimitsEnd;
    VehicleGear gears[VEHICLE_GEAR_COUNT];
    s32 targetTorque, driveTorque, wheelTorqueLimit;
    s32 torquePerWheel, driveFactor;
    s32 invertedFrames;
    s16 contactTimer;
    u8 bodyContactCount;
    u8 impactSoundCooldown;
    struct TrackedSound *trailSound;
    u8 reservedCF4[0xD00 - 0xCF4];
    s8 mode;
    u8 reservedD01[0xD74 - 0xD01];
    VehicleActionWeights actionWeights[AI_TARGET_GROUPS];
    struct BattleVehicle *currentTarget;
    u8 reservedE68[0xF50 - 0xE68];
    s32 playerIndex, viewport, character;
    VehicleControl controls;
    DriveSettings *driveSettings;
    s32 shiftInput;
    s32 wheelSpeedDisplay;
    struct Entity *burnEffect;
    s32 burnActive;
    struct MapQuad *trailHead, *trailTail;
    s32 trailCount;
    s32 recoveryTimer;
    s32 turboEnergy;
    s32 maxTurboEnergy;
    s32 specialEnergy, maxSpecialEnergy;
    s32 health, maxHealth;
    s32 frozenFrames;
} VehicleVitals;

void appendWheelTrail(VehicleVitals *vehicle, struct MapQuad *quad);
void applyVehicleContactSprings(VehicleVitals *vehicle);
void transformContactPoints(VehicleVitals *vehicle);
void resolveVehicleContactCollisions(VehicleVitals *vehicle);
void updateVehicleContacts(VehicleVitals *vehicle);
void rightOverturnedVehicle(VehicleVitals *vehicle);
void resetVehicleTransformAndMotion(VehicleVitals *vehicle, const Matrix *transform);
void updateVehicleContactRecovery(VehicleVitals *vehicle);
void extinguishVehicleBurnEffect(VehicleVitals *vehicle);
void explodeVehicle(VehicleVitals *vehicle, s32 *impactPosition);
void setVehicleGeometry(VehicleVitals *vehicle, s32 geometry);
void updateVehicleDamageAppearance(VehicleVitals *vehicle);
s32 applyVehicleDamage(VehicleVitals *vehicle, u8 *source, s32 damage, s32 *impactPosition,
                  const char *format, ...);

s32 updateVehicleWheels(VehicleVitals *vehicle);
void vehicleDestructionNoop(VehicleVitals *vehicle);

#endif
