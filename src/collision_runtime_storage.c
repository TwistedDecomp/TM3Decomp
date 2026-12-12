/* Runtime BSS represented by zeros in the retail file padding. */
#include "asset_slot.h"
#include "contact_surface.h"
#include "effect_position.h"
#include "map_collision.h"
#include "navigation_map.h"
#include "weapon_impulse.h"

#define STORAGE(name) __attribute__((section(".sdata." #name)))

MapCollisionTable mapCollisionTable STORAGE(mapCollisionTable) = { 0 };
NavigationMap navigationMap STORAGE(navigationMap) = { 0 };
s16 contactNormalQ12[2][4] STORAGE(contactNormalQ12) = { 0 };
s32 relativeContactVelocity[3] STORAGE(relativeContactVelocity) = { 0 };
s32 normalImpulse[3] STORAGE(normalImpulse) = { 0 };
s32 localCornerFromFaceCenter[3] STORAGE(localCornerFromFaceCenter) = { 0 };
s32 stagedCornerImpulse[2][8][3] STORAGE(stagedCornerImpulse) = { 0 };
s16 frameTravel[2][4] STORAGE(frameTravel) = { 0 };
s32 fixedWheelStaticFriction[9] STORAGE(fixedWheelStaticFriction) = { 0 };
s32 bodyStaticFriction[9] STORAGE(bodyStaticFriction) = { 0 };
s32 fixedWheelSlidingFriction[9] STORAGE(fixedWheelSlidingFriction) = { 0 };
s32 bodySlidingFriction[9] STORAGE(bodySlidingFriction) = { 0 };
s32 steeredWheelStaticFriction[9] STORAGE(steeredWheelStaticFriction) = { 0 };
s32 steeredWheelSlidingFriction[9] STORAGE(steeredWheelSlidingFriction) = { 0 };
s32 contactVelocityDrag[9] STORAGE(contactVelocityDrag) = { 0 };
CarAssetSlot carAssetSlots[CAR_ASSET_SLOT_COUNT] STORAGE(carAssetSlots) = { 0 };
u32 bandImpulseMagnitudes[48] STORAGE(bandImpulseMagnitudes) = { 0 };
EffectOffset groundRayEnds[8][5] STORAGE(groundRayEnds) = { 0 };
s32 weaponImpulseThresholds[6] STORAGE(weaponImpulseThresholds) = { 0 };
