#include "burst_particle.h"
#include "vehicle_projectile.h"
#include "entity_dispatch.h"
#include "model_debris.h"
#include "polygon_debris.h"

/* EntityType describes the arguments supplied by the retail O32 callers.
 * Use C89 address-only declarations for callbacks with private payload
 * types or unused trailing arguments. Only initializers return a value. */

/* Initialize */
extern s32 initializeVehicleEntity();
extern s32 initializeBullet();
extern s32 initializePickup(struct Entity *entity, void *arguments);
extern s32 initializeMapTransition();
extern s32 initializeBurstParticle(struct Entity *entity, void *arguments);
extern s32 initializeParticleTriangles();
extern s32 initSpriteEffect(struct Entity *entity, void *arguments);
extern s32 initializeVehicleTransformTrigger(struct Entity *entity, void *arguments);
extern s32 initProjectile();
extern s32 initializeMovingRing();
extern s32 initializeGroundEffect(struct Entity *entity, void *arguments);
extern s32 initTexturedQuadEffect(struct Entity *entity, void *arguments);
extern s32 initializeDelayedCallback();
extern s32 initModelDebris(struct Entity *payload, void *arguments);
extern s32 initPolygonDebris();
extern s32 initializeGroundVortex(struct Entity *entity, void *arguments);
extern s32 initializeCollisionCorner(struct Entity *entity, void *arguments);
extern s32 initMovingEffect(struct Entity *entity, void *arguments);
extern s32 initAnimatedEffect(struct Entity *entity, void *arguments);
extern s32 initializeFlameEmitter();
extern s32 initializeMapStrip(struct Entity *entity, void *arguments);
extern s32 initializeWheelTrailQuad();
extern s32 initializeTrackedSound();
extern s32 initializeGridEntity();
extern s32 initializeTexturedRibbon();
extern s32 initializeRotatingQuad();
extern s32 initializeMapSprite();
extern s32 initializeMovingMapSprite();
extern s32 initializeFallingMapSprite();
extern s32 initializeTravelingQuad();
extern s32 initTravelingQuadEmitter();

/* Update */
extern void updateVehicleFrame();
extern void updateBulletFlight();
extern void updatePickupRespawn();
extern void updateMapTransition();
extern void updateBurstParticle();
extern void updateParticleTriangles();
extern void updateSpriteEffect();
extern void updateVehicleTransformTrigger();
extern void updateMovingAreaEffect();
extern void updateGroundEffect();
extern void updateDelayedCallback();
extern void updateModelDebris();
extern void updatePolygonDebris();
extern void updateGroundAreaEffect();
extern void updateMovingEffect();
extern void updateAnimatedEffect(struct Entity *entity);
extern void updateFlameEmitter();
extern void updateMapStrip(struct Entity *entity);
extern void updateTrackedEffectPosition();
extern void updateGridEntity();
extern void updateTexturedRibbon();
extern void updateRotatingQuad();
extern void updateMapSprite(struct Entity *entity);
extern void updateMovingMapSprite(struct Entity *entity);
extern void updateFallingMapSprite();
extern void updateTravelingQuad();
extern void updateTravelingQuadEmitter();

/* Draw */
extern void drawVehicle();
extern void drawPickup();
extern void drawMapTransition();
extern void drawBurstParticle();
extern void drawParticleTriangles(struct Entity *entity, u32 *orderingTable, u8 **cursor, u8 *limit, Matrix *view);
extern void drawSpriteEffect();
extern void drawRingEffect(struct Entity *entity, u32 *orderingTable, u8 **cursor, u8 *limit, Matrix *view);
extern void drawGroundEffect();
extern void drawTexturedQuadEffect();
extern void drawModelDebris();
extern void drawPolygonDebris();
extern void drawGroundVortex();
extern void drawMovingEffect();
extern void drawAnimatedEffect();
extern void drawMapStrip(struct Entity *entity, u32 *orderingTable, u8 **packet, u8 *limit, Matrix *view);
extern void drawMapQuad();
extern void drawGridEntity();
extern void drawTexturedRibbon();
extern void drawRotatingQuad();
extern void drawMapSprite();
extern void drawMovingMapSprite();
extern void drawFallingMapSprite();
extern void drawTravelingQuad(struct Entity *entity, u32 *orderingTable, u8 **cursor, u8 *limit, Matrix *view);

/* Destroy */
extern void destroyVehicleEntity();
extern void clearLinkedPickupList();
extern void destroyBurstParticle();
extern void destroyMovingRing();
extern void destroyGroundEffect();
extern void destroyGroundVortex();
extern void destroyMovingEffect();
extern void destroyAnimatedEffect();
extern void destroyFlameEmitter();
extern void restoreMapStripTint(struct Entity *entity);
extern void releaseTrackedSoundVoice();
extern void destroyGridEntity();
extern void destroyRotatingQuad();
extern void destroyTravelingQuad();
extern void destroyTravelingQuadEmitter();

/* Payload size in bytes, initialize, update, draw, destroy. */
EntityType entityTypes[ENTITY_KIND_COUNT] = {
    [ENTITY_VEHICLE] = {
        0x1134, initializeVehicleEntity, updateVehicleFrame, drawVehicle, destroyVehicleEntity
    },
    [ENTITY_BULLET] = {
        0x68, initializeBullet, updateBulletFlight, drawProjectedLine, 0
    },
    [ENTITY_PICKUP] = {
        0x34, initializePickup, updatePickupRespawn, drawPickup, clearLinkedPickupList
    },
    [ENTITY_MAP_TRANSITION] = {
        0x5C, initializeMapTransition, updateMapTransition, drawMapTransition, 0
    },
    [ENTITY_BURST_PARTICLE] = {
        0x20, initializeBurstParticle, updateBurstParticle, drawBurstParticle, destroyBurstParticle
    },
    [ENTITY_PARTICLE_TRIANGLES] = {
        0x248, initializeParticleTriangles, updateParticleTriangles, drawParticleTriangles, 0
    },
    [ENTITY_SPRITE_EFFECT] = {
        0x1C, initSpriteEffect, updateSpriteEffect, drawSpriteEffect, 0
    },
    [ENTITY_VEHICLE_TRANSFORM_TRIGGER] = {
        0x10, initializeVehicleTransformTrigger, updateVehicleTransformTrigger, 0, 0
    },
    [ENTITY_PROJECTILE] = {
        0x158, initProjectile, updateProjectileFromDefinition, drawProjectileFromDefinition, destroyProjectileFromDefinition
    },
    [ENTITY_MOVING_RING] = {
        0x134, initializeMovingRing, updateMovingAreaEffect, drawRingEffect, destroyMovingRing
    },
    [ENTITY_GROUND_EFFECT] = {
        0x2C, initializeGroundEffect, updateGroundEffect, drawGroundEffect, destroyGroundEffect
    },
    [ENTITY_TEXTURED_QUAD] = {
        0x18, initTexturedQuadEffect, 0, drawTexturedQuadEffect, 0
    },
    [ENTITY_DELAYED_CALLBACK] = {
        0x2C, initializeDelayedCallback, updateDelayedCallback, 0, 0
    },
    [ENTITY_MODEL_DEBRIS] = {
        sizeof(ModelDebris), initModelDebris, updateModelDebris, drawModelDebris, 0
    },
    [ENTITY_POLYGON_DEBRIS] = {
        sizeof(PolygonDebris), initPolygonDebris, updatePolygonDebris, drawPolygonDebris, 0
    },
    [ENTITY_GROUND_VORTEX] = {
        0x58, initializeGroundVortex, updateGroundAreaEffect, drawGroundVortex, destroyGroundVortex
    },
    [ENTITY_COLLISION_CORNER] = {
        0x8, initializeCollisionCorner, 0, 0, 0
    },
    [ENTITY_MOVING_EFFECT] = {
        0x44, initMovingEffect, updateMovingEffect, drawMovingEffect, destroyMovingEffect
    },
    [ENTITY_ANIMATED_EFFECT] = {
        0x34, initAnimatedEffect, updateAnimatedEffect, drawAnimatedEffect, destroyAnimatedEffect
    },
    [ENTITY_FLAME_EMITTER] = {
        0x28, initializeFlameEmitter, updateFlameEmitter, 0, destroyFlameEmitter
    },
    [ENTITY_MAP_STRIP] = {
        0x50, initializeMapStrip, updateMapStrip, drawMapStrip, restoreMapStripTint
    },
    [ENTITY_WHEEL_TRAIL_QUAD] = {
        0x28, initializeWheelTrailQuad, 0, drawMapQuad, 0
    },
    [ENTITY_TRACKED_SOUND] = {
        0x2C, initializeTrackedSound, updateTrackedEffectPosition, 0, releaseTrackedSoundVoice
    },
    [ENTITY_GRID_ENTITY] = {
        0x38, initializeGridEntity, updateGridEntity, drawGridEntity, destroyGridEntity
    },
    [ENTITY_TEXTURED_RIBBON] = {
        0xE0, initializeTexturedRibbon, updateTexturedRibbon, drawTexturedRibbon, 0
    },
    [ENTITY_ROTATING_QUAD] = {
        0xA8, initializeRotatingQuad, updateRotatingQuad, drawRotatingQuad, destroyRotatingQuad
    },
    [ENTITY_MAP_SPRITE] = {
        0x20, initializeMapSprite, updateMapSprite, drawMapSprite, 0
    },
    [ENTITY_MOVING_MAP_SPRITE] = {
        0x28, initializeMovingMapSprite, updateMovingMapSprite, drawMovingMapSprite, 0
    },
    [ENTITY_FALLING_MAP_SPRITE] = {
        0x2C, initializeFallingMapSprite, updateFallingMapSprite, drawFallingMapSprite, 0
    },
    [ENTITY_TRAVELING_QUAD] = {
        0x58, initializeTravelingQuad, updateTravelingQuad, drawTravelingQuad, destroyTravelingQuad
    },
    [ENTITY_TRAVELING_QUAD_EMITTER] = {
        0x50, initTravelingQuadEmitter, updateTravelingQuadEmitter, 0, destroyTravelingQuadEmitter
    },
};
