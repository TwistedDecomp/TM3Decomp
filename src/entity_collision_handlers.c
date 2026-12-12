#include "entity_dispatch.h"

/* The O32 call site supplies two payload pointers and discards the s32
 * result. Individual handlers use kind-specific views of those words. */
extern s32 resolveVehicleCollision();
extern s32 testContactAgainstVehicle();
extern s32 handleVehiclePickupContact();
extern s32 refreshVehicleEffect();
extern s32 applyVehicleTransformTrigger();
extern s32 recordProjectileVehicleContact();
extern s32 applyRingContactDamage();
extern s32 handleGroundEffectVehicleContact();
extern s32 applyGroundContactImpulse();
extern s32 checkEntityPairCollision();
extern s32 applyAnimatedEffectContact();
extern s32 applyMapStripContact(struct Entity *vehicle, struct Entity *strip);
extern s32 applyFixedContactDamage();
extern s32 applyVariableContactDamage();
extern s32 applyRibbonContactDamage();
extern s32 applyTravelingQuadContact();

/* Unspecified pairs, including every pair with kind 30, are null. */
CollisionCallback entityCollisionCallbacks[ENTITY_PAIR_COUNT] = {
    [ENTITY_PAIR_INDEX(ENTITY_VEHICLE, ENTITY_VEHICLE)] = resolveVehicleCollision,
    [ENTITY_PAIR_INDEX(ENTITY_VEHICLE, ENTITY_BULLET)] = testContactAgainstVehicle,
    [ENTITY_PAIR_INDEX(ENTITY_VEHICLE, ENTITY_PICKUP)] = handleVehiclePickupContact,
    [ENTITY_PAIR_INDEX(ENTITY_VEHICLE, ENTITY_SPRITE_EFFECT)] = refreshVehicleEffect,
    [ENTITY_PAIR_INDEX(ENTITY_VEHICLE, ENTITY_VEHICLE_TRANSFORM_TRIGGER)] = applyVehicleTransformTrigger,
    [ENTITY_PAIR_INDEX(ENTITY_VEHICLE, ENTITY_PROJECTILE)] = recordProjectileVehicleContact,
    [ENTITY_PAIR_INDEX(ENTITY_VEHICLE, ENTITY_MOVING_RING)] = applyRingContactDamage,
    [ENTITY_PAIR_INDEX(ENTITY_VEHICLE, ENTITY_GROUND_EFFECT)] = handleGroundEffectVehicleContact,
    [ENTITY_PAIR_INDEX(ENTITY_VEHICLE, ENTITY_GROUND_VORTEX)] = applyGroundContactImpulse,
    [ENTITY_PAIR_INDEX(ENTITY_VEHICLE, ENTITY_COLLISION_CORNER)] = checkEntityPairCollision,
    [ENTITY_PAIR_INDEX(ENTITY_VEHICLE, ENTITY_ANIMATED_EFFECT)] = applyAnimatedEffectContact,
    [ENTITY_PAIR_INDEX(ENTITY_VEHICLE, ENTITY_MAP_STRIP)] = applyMapStripContact,
    [ENTITY_PAIR_INDEX(ENTITY_BULLET, ENTITY_GRID_ENTITY)] = applyFixedContactDamage,
    [ENTITY_PAIR_INDEX(ENTITY_PROJECTILE, ENTITY_GRID_ENTITY)] = applyVariableContactDamage,
    [ENTITY_PAIR_INDEX(ENTITY_VEHICLE, ENTITY_TEXTURED_RIBBON)] = applyRibbonContactDamage,
    [ENTITY_PAIR_INDEX(ENTITY_VEHICLE, ENTITY_TRAVELING_QUAD)] = applyTravelingQuadContact,
};
