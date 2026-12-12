#include "gte_vector.h"
#include "entity_spawn_args.h"
#include "vehicle_special_sound.h"
#include "psyq_matrix.h"
#include "scaled_position.h"
#include "moving_effect.h"
#include "map_collision.h"
#include "impact_positions.h"
#include "map_effect.h"
#include "effect_model.h"
#include "gte_rotation.h"
#include "ground_area_effect.h"
#include "entity_spawn.h"
#include "entity_dispatch.h"
#include "map_target_effect.h"
#include "field_offset.h"
#include "vehicle_health.h"
#include "vehicle_weapons.h"
#include "battle_vehicle.h"
#include "effect_spawn_callbacks.h"
#include "owner_effect_transform.h"
#include "vehicle_effect_trail.h"

s32 spaceshipRibbonDamage = 0;
s32 mapStripImpactImpulse = 0;
s32 projectileDirectionYStep = 0;
s32 mapStripDamage = 0;
s32 lightningRange = 0;
TerrainRenderData *terrainRenderData = 0;
s32 freezeDurationQ12 = 0;
u16 groundRayRadius = 0;
u8 overlayTintRed __attribute__((aligned(4))) = 0;
u8 overlayTintGreen = 0;
u8 overlayTintBlue = 0;
s32 spaceshipRange = 0;
s32 pairedEffectsRingRadialImpulse = 0;
s32 pairedEffectsRingLift = 0;
RingImpulse projectileRingImpulse = {0, 0};
s32 axelRingRadialImpulse = 0;
s32 axelRingLift = 0;
s32 electricArcImpulseY = 0;
s32 electricArcDurationQ12 = 0;
s32 offsetEffectsRingRadialImpulse = 0;
s32 offsetEffectsRingLift = 0;
s32 eyeRingRadialImpulse = 0;
s32 eyeRingLift = 0;
RingImpulse burstRingImpulse = {0, 0};
s32 electricArcRibbonDamage = 0;
s32 mapStripDurationQ12 = 0;
s32 vortexRingRadialImpulse = 0;
s32 vortexRingLift = 0;
s32 mapStripSpeed = 0;
u16 groundRayMapDamage = 0;
s32 lightningImpulseY = 0;
s32 lightningDurationQ12 = 0;
s32 spaceshipImpulseY = 0;
s32 spaceshipDurationQ12 = 0;
s32 lightningRibbonDamage = 0;
s32 electricArcRange = 0;


void drawGroundEffect(GroundEffect *effect, u32 *orderingTable, u8 **packet, u8 *limit, Matrix *view) {
    Matrix transform;
    TerrainRenderData *settings;

    PushMatrix();
    CompMatrix(view, &effect->matrix.transform, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);

    if (effect->variant == 1) {
        settings = terrainRenderData;
        drawEffectModelTextured(&settings->models[7], settings->faces, settings->vertices,
                      0, orderingTable, packet, limit);
    } else {
        settings = terrainRenderData;
        drawEffectModelTextured(&settings->models[5], settings->faces, settings->vertices,
                      0, orderingTable, packet, limit);
    }
    PopMatrix();
}

void drawGroundVortex(GroundAreaEffect *effect, u32 *orderingTable, u8 **packet, u8 *limit, Matrix *view) {
    TerrainRenderData *settings;
    Matrix transform;
    PushMatrix();
    CompMatrix(view, &effect->matrix.transform, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);
    settings = terrainRenderData;
    drawEffectModelTinted(&settings->models[2], settings->faces, settings->vertices,
                  0,
                  effect->color,
                  orderingTable, packet, limit);
    PopMatrix();
}

void drawRicochetModel(VehicleEffect *projectile, u32 *orderingTable, u8 **packet, u8 *limit, Matrix *view) {
    TerrainRenderData *settings;
    Matrix transform;
    PushMatrix();
    CompMatrix(view, &projectile->transform, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);
    settings = terrainRenderData;
    drawEffectModelTextured(&settings->models[8], settings->faces, settings->vertices,
                  0, orderingTable, packet, limit);
    PopMatrix();
}

void drawMovingEffect(MovingEffect *object, u32 *orderingTable, u8 **packet, u8 *limit, Matrix *view) {
    Matrix transform;
    MapVertex corners[4];
    TerrainRenderData *settings = terrainRenderData;
    const QuadTexture *material;

    drawBillboardQuad(&object->current, settings->sets[0].width, settings->sets[0].height,
                  0x80808080, settings->sets[0].frames[0].texture, orderingTable, packet, 1, limit);
    PushMatrix();
    CompMatrix(view, &object->transform, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);

    material = object->sequence->frames[object->frame].texture;
    corners[2].x = -70;
    corners[0].x = -70;
    corners[3].x = 70;
    corners[1].x = 70;
    corners[1].z = -400;
    corners[0].z = -400;
    corners[3].z = 0;
    corners[2].z = 0;
    corners[3].y = 0;
    corners[2].y = 0;
    corners[1].y = 0;
    corners[0].y = 0;
    drawTexturedQuad(corners, 0x808080, material, orderingTable, packet, 1, limit, 0x40);
    PopMatrix();
}

void drawHeavyProjectileModel(VehicleEffect *projectile, u32 *orderingTable, u8 **packet, u8 *limit, Matrix *view) {
    Matrix transform;

    if (projectile->countdown == 0) {
        TerrainRenderData *settings;

        PushMatrix();
        CompMatrix(view, &projectile->transform, &transform);
        SetRotMatrix(&transform);
        SetTransMatrix(&transform);

        settings = terrainRenderData;
        drawEffectModelTextured(&settings->models[1], settings->faces, settings->vertices,
                      0, orderingTable, packet, limit);
        PopMatrix();

        if (projectile->drawShadow != 0) {
            drawProjectileShadow(projectile, orderingTable, packet, limit, view);
        }
    }
}

void drawMissileModel(VehicleEffect *projectile, u32 *orderingTable, u8 **packet, u8 *limit, Matrix *view) {
    TerrainRenderData *settings;
    Matrix transform;

    if (projectile->trailMode == 1) {
        drawProjectileTrail(projectile, orderingTable, packet, limit);
    }
    if (projectile->countdown != 0) {
        return;
    }
    PushMatrix();
    CompMatrix(view, &projectile->transform, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);
    settings = terrainRenderData;
    drawEffectModelTextured(&settings->models[0], settings->faces, settings->vertices, 0, orderingTable, packet, limit);
    PopMatrix();
    if (projectile->drawShadow) {
        drawProjectileShadow(projectile, orderingTable, packet, limit, view);
    }
}

void updateAnimatedLateralProjectile(VehicleEffect *projectile) {
    s32 frame;

    updateLateralTrackingProjectile((struct Entity *)projectile);
    spawnScatteredRisingParticle(&projectile->current, terrainRenderData->sets[0].width);
    if ((u32)projectile->animationTicks >= 2) {
        frame = projectile->animationFrame + 1;
        projectile->animationFrame = frame;
        if ((u8)frame >= projectile->sequence->count) {
            projectile->animationFrame = 0;
        }
        projectile->animationTicks = 0;
    }
    projectile->animationTicks++;
}

void drawCrossQuadProjectile(VehicleEffect *projectile, u32 *orderingTable, u8 **packet, u8 *limit, Matrix *view) {
    MapVertex corners[4];
    Matrix transform;
    TerrainRenderData *settings;
    const QuadTexture *material;

    if (projectile->trailMode == 1) {
        drawProjectileTrail(projectile, orderingTable, packet, limit);
    }
    if (projectile->countdown != 0) {
        return;
    }

    settings = terrainRenderData;
    drawBillboardQuad(&projectile->current,
                  settings->sets[0].width,
                  settings->sets[0].height,
                  0x80808080,
                  settings->sets[0].frames[0].texture,
                  orderingTable, packet, 1, limit);
    PushMatrix();

    CompMatrix(view, &projectile->transform, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);

    material = projectile->sequence->frames[projectile->animationFrame].texture;

    corners[1].z = -0x190;
    corners[0].z = -0x190;
    corners[2].x = -0x46;
    corners[0].x = -0x46;
    corners[3].x = 0x46;
    corners[1].x = 0x46;
    corners[3].z = 0;
    corners[2].z = 0;
    corners[3].y = 0;
    corners[2].y = 0;
    corners[1].y = 0;
    corners[0].y = 0;
    drawTexturedQuad(corners, 0x808080, material, orderingTable, packet, 1, limit, 0x40);

    corners[3].x = 0;
    corners[2].x = 0;
    corners[1].x = 0;
    corners[0].x = 0;
    corners[2].y = 0x46;
    corners[0].y = 0x46;
    corners[3].y = -0x46;
    corners[1].y = -0x46;
    drawTexturedQuad(corners, 0x808080, material, orderingTable, packet, 1, limit, 0);

    PopMatrix();

    if (projectile->drawShadow == 0) {
        return;
    }
    drawProjectileShadow(projectile, orderingTable, packet, limit, view);
}

void drawRedCrossQuadProjectile(VehicleEffect *projectile, u32 *orderingTable, u8 **packet, u8 *limit, Matrix *view) {
    MapVertex corners[4];
    Matrix transform;
    TerrainRenderData *settings;
    const QuadTexture *material;

    if (projectile->trailMode == 1) {
        drawProjectileTrail(projectile, orderingTable, packet, limit);
    }
    if (projectile->countdown) {
        return;
    }

    settings = terrainRenderData;
    drawBillboardQuad(&projectile->current,
                  settings->sets[0].width,
                  settings->sets[0].height,
                  0xA00000,
                  settings->sets[0].frames[0].texture,
                  orderingTable, packet, 1, limit);
    PushMatrix();

    CompMatrix(view, &projectile->transform, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);

    material = projectile->sequence->frames[projectile->animationFrame].texture;

    corners[2].x = -0x46;
    corners[0].x = -0x46;
    corners[3].x = 0x46;
    corners[1].x = 0x46;
    corners[1].z = -0x190;
    corners[0].z = -0x190;
    corners[3].z = 0;
    corners[2].z = 0;
    corners[3].y = 0;
    corners[2].y = 0;
    corners[1].y = 0;
    corners[0].y = 0;

    drawTexturedQuad(corners,
                  0xA00000,
                  material,
                  orderingTable, packet, 1, limit, 0x40);

    corners[3].x = 0;
    corners[2].x = 0;
    corners[1].x = 0;
    corners[0].x = 0;
    corners[2].y = 0x46;
    corners[0].y = 0x46;
    corners[3].y = -0x46;
    corners[1].y = -0x46;

    drawTexturedQuad(corners,
                  0xA00000,
                  material,
                  orderingTable, packet, 1, limit, 0x40);
    PopMatrix();

    if (projectile->drawShadow) {
        drawProjectileShadow(projectile, orderingTable, packet, limit, view);
    }
}

void drawMortarModel(VehicleEffect *projectile, u32 *orderingTable, u8 **packet, u8 *limit, Matrix *view) {
    TerrainRenderData *settings;
    Matrix transform;

    if (projectile->trailMode == 1) {
        drawProjectileTrail(projectile, orderingTable, packet, limit);
    }
    if (projectile->countdown != 0) {
        return;
    }
    PushMatrix();
    CompMatrix(view, &projectile->transform, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);
    settings = terrainRenderData;
    drawEffectModelTextured(&settings->models[4], settings->faces, settings->vertices, 0, orderingTable, packet, limit);
    PopMatrix();
    if (projectile->drawShadow) {
        drawProjectileShadow(projectile, orderingTable, packet, limit, view);
    }
}

void drawFlowerPowerModel(VehicleEffect *projectile, u32 *orderingTable, u8 **packet, u8 *limit, Matrix *view) {
    TerrainRenderData *settings;
    Matrix transform;
    Matrix rotated;

    PushMatrix();
    rotated = projectile->transform;
    RotMatrixY((s32)projectile->age << 7, &rotated);
    CompMatrix(view, &rotated, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);
    settings = terrainRenderData;
    drawEffectModelTextured(&settings->models[6], settings->faces, settings->vertices, 0, orderingTable, packet, limit);
    PopMatrix();
    if (projectile->drawShadow) {
        drawProjectileShadow(projectile, orderingTable, packet, limit, view);
    }
}

void drawTumblingProjectileModel(VehicleEffect *projectile, u32 *orderingTable, u8 **packet, u8 *limit, Matrix *view) {
    TerrainRenderData *settings;
    Matrix transform;
    Matrix rotated;
    if (projectile->countdown) {
        return;
    }

    PushMatrix();
    rotated = projectile->transform;
    RotMatrixY((s32)projectile->age << 7, &rotated);
    RotMatrixX(-((s32)projectile->age << 8), &rotated);
    CompMatrix(view, &rotated, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);
    settings = terrainRenderData;
    drawEffectModelTextured(&settings->models[3], settings->faces, settings->vertices, 0, orderingTable, packet, limit);
    PopMatrix();
    if (projectile->drawShadow) {
        drawProjectileShadow(projectile, orderingTable, packet, limit, view);
    }
}

s32 initTravelingQuadEmitter(struct OwnerEffect *effect, void *arguments) {
    s32 requested;
    s32 lowerBounded;
    s32 upperDelta;

    effect->owner = NEXT_SPAWN_ARG(arguments, u8 *);
    effect->lifetime = NEXT_SPAWN_ARG(arguments, s32);
    requested = NEXT_SPAWN_ARG(arguments, s32);
    effect->age = 0;
    effect->frame = 0;
    effect->textures = &terrainRenderData->sets[2];

    /* The signed masks clamp the requested value to the range 1 through 30. */
    lowerBounded = 1 - ((1 - requested) & ((1 - requested) >> 31));
    upperDelta = 30 - lowerBounded;
    effect->field40 = (upperDelta & (upperDelta >> 31)) + lowerBounded;
    return updateOwnerEffectTransform(effect);
}

void freezeProjectileVictim(u8 *entity, u8 *target) {
    u32 scale = freezeDurationQ12;
    ((VehicleVitals *)target)->frozenFrames = (scale * 30 + 0x800) >> 12;
    spawnBurstParticle(&((VehicleEffect *)entity)->current, 0, 0x100, 0, 0, BURST_DEFAULT_VOLUME);
}

typedef struct { s16 coord[3]; } Vec3s;

void destroyGroundVortex(GroundAreaEffect *effect) {
    Vec3s point;
    s32 color;
    s16 *source = entityHeaderFromPayload(effect)->position;
    s16 *position = point.coord;
    s32 x, y, z;

    x = source[0];
    y = source[1];
    z = source[2];
    point.coord[0] = x;
    position[1] = y;
    position[2] = z;

    color = 0x400000;
    point.coord[1] -= 100;

    spawnEntity(ENTITY_MOVING_RING, position, &color, 0x30, 0x400, 0x180, 0xF,
                  effect->owner, 0, 0, 0, 1, vortexRingRadialImpulse, vortexRingLift, 1);

    point.coord[1] -= 100;
    spawnBurstAndTriangleEffects(position);
}

/* Variant 8 (OUTLAW): spawn owner-attached electric arc node (kind 0x19, RotatingQuad). */
void spawnElectricArcSpecial(u8 *owner) {
    s32 size = (u32)(electricArcDurationQ12 * 30 + 0x800) >> 12;
    spawnEntity(ENTITY_ROTATING_QUAD, owner, size, 0, electricArcRange, electricArcImpulseY, electricArcRibbonDamage);
}

struct Entity *toggleEyeMarker(u8 *owner, s32 kind) {
    VehicleArsenal *arsenal = (VehicleArsenal *)owner;
    VehicleVitals *vehicle = (VehicleVitals *)owner;
    EffectPosition position, direction, activePosition;
    s32 delta[3];
    Matrix transform;

    if (arsenal->slots[WEAPON_SLOT_EYE].active) {
        s32 index = 0;
        while (MAP_TARGET_KIND(activeTileMap, index) &&
               MAP_TARGET_KIND(activeTileMap, index) != 2 && index < 128) {
            ++index;
        }
        if (MAP_TARGET_KIND(activeTileMap, index) == 2 && index < 128) {
            const s16 *origin = entityHeaderFromPayload(arsenal->slots[WEAPON_SLOT_EYE].active)->position;
            EffectPosition *marker = &activePosition;
            s32 x = origin[0];
            s32 y = origin[1];
            s32 z = origin[2];

            marker->x = x;
            marker->y = y;
            marker->z = z;
            setEffectPosition(&position,
                              activeTileMap->spawnPoints[index].position.x,
                              activeTileMap->spawnPoints[index].position.y,
                              activeTileMap->spawnPoints[index].position.z);
            {
                s32 *offset = delta;
                s32 dx = activePosition.x - position.x;
                s32 dy = activePosition.y - position.y;
                s32 dz = activePosition.z - position.z;
                offset[0] = dx;
                offset[1] = dy;
                offset[2] = dz;
                gteNormalizeVec32To16(offset, &direction.x);
            }
            buildTargetOrientation(&transform, &direction);
            orthonormalizeRotationColumns(&transform, 2, 0);
            launchMapStrip(arsenal, &position, &transform);
        }
        requestEntityRemoval(arsenal->slots[WEAPON_SLOT_EYE].active);
        arsenal->slots[WEAPON_SLOT_EYE].active = 0;
    } else {
        position.x = (vehicle->contacts[5].transformed.x + vehicle->contacts[4].transformed.x) / 2;
        position.y = (vehicle->contacts[5].transformed.y + vehicle->contacts[4].transformed.y) / 2;
        position.z = (vehicle->contacts[5].transformed.z + vehicle->contacts[4].transformed.z) / 2;
        arsenal->slots[WEAPON_SLOT_EYE].active = spawnEntity(
            arsenal->slots[WEAPON_SLOT_EYE].entityKind, arsenal->slots[WEAPON_SLOT_EYE].variant,
            arsenal, &position);
    }
    return arsenal->slots[WEAPON_SLOT_EYE].active;
}

struct Entity *fireMapLightning(u8 *owner, s32 mode) {
    struct Entity *last = 0;
    s32 i;
    s16 position[3];
    s16 *out;

    for (i = 0; i < 128; i++) {
        const u8 *base = (const u8 *)activeTileMap + i * sizeof(MapSpawnPoint);
        if (base[MAP_POINT_OFFSET(kind)] == MAP_TARGET_LIGHTNING) {
            s32 x = READ_FIELD(base, TileMap, spawnPoints[0].position.x);
            s32 scale = lightningDurationQ12;
            s32 y = READ_FIELD(base, TileMap, spawnPoints[0].position.y);
            s32 z = READ_FIELD(base, TileMap, spawnPoints[0].position.z);

            out = position;
            position[0] = x;
            out[1] = y;
            out[2] = z;
            last = spawnEntity(ENTITY_ROTATING_QUAD, 0, (u32)(scale * 30 + 0x800) >> 12,
                                 out, lightningRange, lightningImpulseY, lightningRibbonDamage);
        } else if (base[MAP_POINT_OFFSET(kind)] == 0) {
            break;
        }
    }
    return last;
}

struct Entity *fireSpaceshipWeapon(u8 *owner, s32 mode) {
    struct Entity *last = 0;
    s32 i;
    s16 position[3];
    s16 *out;

    for (i = 0; i < 128; i++) {
        const u8 *base = (const u8 *)activeTileMap + i * sizeof(MapSpawnPoint);
        if (base[MAP_POINT_OFFSET(kind)] == MAP_TARGET_SPACESHIP) {
            s32 x = READ_FIELD(base, TileMap, spawnPoints[0].position.x);
            s32 scale = spaceshipDurationQ12;
            s32 y = READ_FIELD(base, TileMap, spawnPoints[0].position.y);
            s32 z = READ_FIELD(base, TileMap, spawnPoints[0].position.z);

            out = position;
            position[0] = x;
            out[1] = y;
            out[2] = z;
            last = spawnEntity(ENTITY_ROTATING_QUAD, 0, (u32)(scale * 30 + 0x800) >> 12,
                                 out, spaceshipRange, spaceshipImpulseY, spaceshipRibbonDamage);
        } else if (base[MAP_POINT_OFFSET(kind)] == 0) {
            break;
        }
    }
    return last;
}

void destroyGroundEffect(GroundEffect *effect) {
    s16 position[3];
    s32 color = 0x808080;
    VehicleArsenal *owner = (VehicleArsenal *)effect->owner;

    if (effect->variant == 0) {
        s16 *source;
        s16 *out;
        s32 x, y, z;

        if (isBattleVehicleRegistered(owner)) {
            owner->slots[WEAPON_SLOT_REMOTE].active = 0;
            consumeWeaponAmmo(owner, WEAPON_SLOT_REMOTE);
        }
        out = position;
        source = entityHeaderFromPayload(effect)->position;
        x = source[0];
        y = source[1];
        z = source[2];
        position[0] = x;
        out[1] = y;
        out[2] = z;
        spawnBurstAndTriangleEffects(out);
        position[1] -= 0x20;
        spawnEntity(ENTITY_MOVING_RING, out, &color, 0x50, 0x555, 0x180, 0x14,
                      effect->owner, 0, 0, terrainRenderData->sets[5].frames[0].texture,
                      1, eyeRingRadialImpulse, eyeRingLift, 1);
        castGroundEffectRays(effect);
    } else if (isBattleVehicleRegistered(owner)) {
        owner->slots[WEAPON_SLOT_EYE].active = 0;
        consumeWeaponAmmo(owner, WEAPON_SLOT_EYE);
    }
}


extern EffectOffset entityEffectOffset[];

void spawnOffsetEffects(u8 *owner, s32 variant) {
    EffectPosition position;
    EffectOffset offset;
    s32 color;
    EffectPosition *source = &((VehicleEffect *)owner)->current;
    EffectPosition *delta = &offset.position;
    offset = entityEffectOffset[0];
    color = 0x202020;
    setEffectPosition(&position, source->x, source->y, source->z);

    spawnRadialBurst(source, 0, 0xA0, 8, 3, 0x300, variant, delta, -1);
    delta->x = 0;
    delta->y = 0;
    delta->z = 0;
    spawnBurstParticle(&position, 1, 0x300, variant, delta, BURST_DEFAULT_VOLUME);
    position.y -= 0x60;
    spawnEntity(ENTITY_MOVING_RING, &position, &color, 0x20, 0x400, 0x180, 15,
                  ((VehicleEffect *)owner)->owner, 0, 0, 0, 1, offsetEffectsRingRadialImpulse, offsetEffectsRingLift, 1);
}

extern void computeVehicleForwardEffectStep(VehicleVitals *vehicle, s16 *direction);

void spawnVehicleEffects(u8 *owner) {
    EffectPosition position;
    s16 direction[3];
    s32 color = 0x808080;
    VehicleVitals *vehicle = (VehicleVitals *)owner;

    setEffectPosition(&position, vehicle->transform.t[0],
                      vehicle->transform.t[1], vehicle->transform.t[2]);
    computeVehicleForwardEffectStep(vehicle, direction);
    position.y -= 20;
    spawnEntity(ENTITY_MOVING_RING, &position, &color, 40, 0, 200, 15, owner, direction,
                  &vehicle->transform, terrainRenderData->sets[4].frames[0].texture,
                  1, axelRingRadialImpulse, axelRingLift, 0);
    spawnVehicleSpecialSound(vehicle, 0x3AC);
}

void spawnRingAndBurst(u8 *effect, s32 variant) {
    const VehicleEffect *projectile = (const VehicleEffect *)effect;
    EffectPosition position;
    s32 color = 0x202020;
    const EffectPosition *origin = &projectile->current;

    setEffectPosition(&position, origin->x, origin->y, origin->z);
    spawnEntity(ENTITY_MOVING_RING, &position, &color, 32, 1024, 128, 30,
                  projectile->owner, 0, 0, 0, 1,
                  burstRingImpulse.radial, burstRingImpulse.lift, 1);
    position.y -= 200;
    spawnBurstParticle(&position, 0, 800, variant, 0, BURST_DEFAULT_VOLUME);
}

void destroyRingProjectile(VehicleEffect *projectile) {
    struct {
        s16 position[3];
        s32 color;
    } spawn;
    const s16 *origin = entityHeaderFromPayload(projectile)->position;
    u8 *owner;
    s16 *point = spawn.position;
    s32 x = origin[0];
    s32 y = origin[1];
    s32 z = origin[2];

    spawn.color = 0x104060;
    point[0] = x;
    point[1] = y;
    point[2] = z;
    spawnEntity(ENTITY_MOVING_RING, point, &spawn.color, 80, 0x400, 0x180, 20,
                  projectile->owner, 0, 0, terrainRenderData->sets[0].frames[0].texture,
                  1, projectileRingImpulse.radial, projectileRingImpulse.lift, 1);
    spawn.position[1] -= 200;
    spawnBurstAndTriangleEffects(point);
    owner = projectile->owner;
    if (isBattleVehicleRegistered(owner)) {
        consumeWeaponAmmo((VehicleArsenal *)owner, projectile->ownerSlot);
    }
}

void spawnPairedEffects(u8 *effect, s32 variant) {
    EffectPosition position;
    s32 color;
    EffectPosition *origin = &((VehicleEffect *)effect)->current;

    color = 0x30;
    setEffectPosition(&position, origin->x, origin->y, origin->z);
    spawnBurstParticle(&position, 0, 0x400, variant, 0, BURST_DEFAULT_VOLUME);
    spawnBurstParticle(&position, 1, 0x400, variant, 0, BURST_DEFAULT_VOLUME);
    position.y -= 32;
    spawnEntity(ENTITY_MOVING_RING, &position, &color, 80, 0x400, 0x180, 10,
                  ((VehicleEffect *)effect)->owner, 0, 0, terrainRenderData->sets[0].frames[0].texture,
                  1, pairedEffectsRingRadialImpulse, pairedEffectsRingLift, 1);
}

void updateMovingEffect(MovingEffect *effect) {
    MapCollisionHit hit;
    EffectPosition midpoint, unit;
    TransformVector displacement, *delta;
    EffectOffset offset;
    EffectPosition *previous = &effect->previous;
    EffectPosition *current = &effect->current;
    EffectPosition *direction = &effect->direction;
    s32 result;

    setEffectPosition(previous, current->x, current->y, current->z);
    gteAddScaledVec16To16Q12(&current->x, 0x88, &direction->x, &current->x);

    midpoint.x = (effect->previous.x + effect->current.x) / 2;
    midpoint.y = (effect->previous.y + effect->current.y) / 2;
    midpoint.z = (effect->previous.z + effect->current.z) / 2;
    setEffectPosition((EffectPosition *)entityHeaderFromPayload(effect)->position,
                      midpoint.x, midpoint.y, midpoint.z);
    delta = &displacement;
    subtractPositions(delta, current, previous);
    entityHeaderFromPayload(effect)->collisionRadius = gteVecLength(&delta->x) / 2;
    effect->direction.y += projectileDirectionYStep;

    result = traceMapSegment(previous, current, 0, &hit);
    if (result == 1) {
        offset = entityEffectOffset[0];
        if (hit.entryIndex != -1) {
            applyMapEntryDamage((u16)effect->mapEntryDamage, hit.entryIndex, current);
        }
        spawnRadialBurst(current, 0, 128, 8, result, 800,
                      mapMaterials[hit.material].surfaceKind, &offset.position, -1);
        requestEntityRemoval(effect);
    } else {
        Matrix *transform = &effect->transform;
        gteNormalizeVec16To16(&direction->x, &unit.x);
        {
            s32 x = effect->current.x, y = effect->current.y, z = effect->current.z;
            transform->t[0] = x;
            transform->t[1] = y;
            transform->t[2] = z;
        }
        transform->m[2] = unit.x;
        transform->m[5] = unit.y;
        transform->m[8] = unit.z;
        transform->m[0] = unit.z;
        transform->m[3] = 0;
        transform->m[6] = -unit.x;
        orthonormalizeRotationColumns(transform, 2, 0);
        if (effect->frameTicks >= 2) {
            if (++effect->frame >= effect->sequence->count) {
                effect->frame = 0;
            }
            effect->frameTicks = 0;
        }
        effect->frameTicks++;
    }
}


#define READ_EFFECT_AXIS(out, matrix, column) { \
    EffectPosition *dest = (out); \
    s32 x = (matrix).m[column]; \
    s32 y = (matrix).m[(column) + 3]; \
    s32 z = (matrix).m[(column) + 6]; \
    dest->x = x; \
    dest->y = y; \
    dest->z = z; \
}

static inline s32 clampTurn(s32 magnitude, s32 limit) {
    s32 difference = limit - magnitude;
    return (difference & (difference >> 31)) + magnitude;
}

void updateLateralTrackingProjectile(struct Entity *entity) {
    VehicleEffect *effect = (VehicleEffect *)entity;
    struct BattleVehicle *target;
    MapVertex correction, steering;
    EffectPosition heading;
    s32 velocity[3], forward[3];
    s32 *motion;

    if (effect->countdown) {
        tickCountdown(effect);
        return;
    }
    if (!advanceVehicleEffect(effect)) {
        resolveProjectileImpact(entity);
        return;
    }
    READ_EFFECT_AXIS(&heading, effect->transform, 2);
    motion = velocity;
    gteScaleVec16To32Q12(motion, effect->speed, &heading.x);
    setEffectPosition(&effect->direction, motion[0], motion[1], motion[2]);

    target = effect->trackingTarget;
    if (target && !isBattleVehicleRegistered(target))
        target = 0;
    if (target) {
        s32 delta[3];
        EffectPosition point, right, up;
        EffectPosition *sample = &point;
        s32 offset, limit;
        copyPosition(sample, (struct Entity *)target);
        delta[0] = (u32)point.x - effect->transform.t[0];
        delta[1] = (u32)point.y - effect->transform.t[1];
        delta[2] = (u32)point.z - effect->transform.t[2];
        /* The original snapshots both axes before taking the horizontal projection. */
        READ_EFFECT_AXIS(&up, effect->transform, 1);
        READ_EFFECT_AXIS(&right, effect->transform, 0);
        offset = (s32)((u32)delta[0] * right.x + (u32)delta[2] * right.z) >> 12;
        limit = effect->turnLimit;
        steering.y = 0;
        if (offset < 0)
            steering.x = -clampTurn(-offset, limit);
        else
            steering.x = clampTurn(offset, limit);
        steering.z = 0;
        ApplyMatrixSV(&effect->transform, &steering, &correction);
        correction.y += (s16)projectileDirectionYStep;
    } else {
        correction.x = 0;
        correction.z = 0;
        correction.y = projectileDirectionYStep;
    }

    {
        s32 *adjusted = velocity;
        EffectPosition *axis = &heading;
        MapVertex *adjust = &correction;
        s32 x = axis->x, y = axis->y, z = axis->z;
        s32 dx = adjust->x, dy = adjust->y, dz = adjust->z;

        x += dx;
        y += dy;
        z += dz;
        adjusted[0] = x;
        adjusted[1] = y;
        adjusted[2] = z;

        gteNormalizeVec32To32(adjusted, forward);
    }
    effect->transform.m[2] = forward[0];
    effect->transform.m[5] = forward[1];
    effect->transform.m[8] = forward[2];
    if (forward[0] && forward[2]) {
        effect->transform.m[0] = forward[2];
        effect->transform.m[3] = 0;
        effect->transform.m[6] = -(u16)forward[0];
    }
    orthonormalizeRotationColumns(&effect->transform, 2, 0);
    finishFlightFrame(effect);
}
