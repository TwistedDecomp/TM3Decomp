#include "gte_vector.h"
#include "scaled_position.h"
#include "octagonal_distance.h"
#include "psyq_matrix.h"
/* Updates vehicle wheels, contact points, orientation, suspension, trails, and wheel effects. */
#include "game_random.h"
#include "rounded_multiply.h"
#include "tracked_sound.h"
#include "common.h"
#include "vehicle_health.h"
#include "map_effect.h"
#include "map_quad.h"
#include "entity_spawn.h"
#include "gte_sqrt.h"
#include "transform_basis.h"

extern void triggerPlayerRumble(s32 player, s32 preset);

static inline void copyTrailPoint(MapVertex *destination, const MapVertex *source) {
    s32 x = source->x, y = source->y, z = source->z;
    destination->x = x;
    destination->y = y;
    destination->z = z;
}

static inline s32 clampRange(s32 value, s32 minimum, s32 maximum) {
    if (value < minimum) {
        return minimum;
    }
    if (value <= maximum) {
        return value;
    }
    return maximum;
}

s32 updateVehicleWheels(VehicleVitals *vehicle) {
    s16 heightOffset[4] __attribute__((aligned(4)));
    s16 forwardAxis[3];
    s16 rightAxis[3];
    s16 upAxis[3];
    s32 rotatedOffset[3];
    s32 velocity[3];
    s32 trailWorld[3];
    s16 trailLocal[4] __attribute__((aligned(4)));
    s16 contactStep[3];
    s16 trailSide[3];
    s32 spriteWorld[3];
    ModelVertex spriteLocal __attribute__((aligned(4)));
    s32 movingWorld[3];
    ModelVertex movingLocal __attribute__((aligned(4)));
    s32 fallingWorld[3];
    ModelVertex fallingLocal __attribute__((aligned(4)));
    s32 trailFlags;
    s32 spriteFlags;
    s32 movingFlags;
    s32 fallingFlags;
    s32 wheelIndex;
    s32 hardImpacts;
    struct VehicleWheel *fastestTrailWheel;
    s16 *localPos;

    s32 rumblePreset;
    s32 soundVolume;
    s32 contactFlags;
    s32 bodyContacts;
    s32 impactSpeed;
    s32 contactSpeed;
    s32 compression;
    s32 activeSound;
    s32 trailPitch;
    s32 firstTrailSound;
    s32 trailSoundCount;
    u8 impactCooldown;
    u8 previousBodyContacts;
    ContactPoint *wheelContact;
    ContactPoint *trailContact;
    TrackedSound *trailSound;
    TrackedSound *fadingSound;
    ModelPart *part;
    s32 *position;
    struct VehicleWheel *wheel;

    vehicle->wheelSpeedDisplay = 0;
    vehicle->shiftInput = 0;
    for (wheel = vehicle->wheels; wheel <= vehicle->lastWheel; wheel++) {
        s32 previous = wheel->angularVelocity;
        s32 step = multiplyShiftRounded(wheel->torque, wheel->torqueStepScale, 18);
        s32 current = wheel->angularVelocity + step;
        s32 previousSign = (previous > 0) - (previous < 0);
        s32 currentSign = (current > 0) - (current < 0);

        wheel->angularVelocity = current;
        if (previousSign == -currentSign) {
            wheel->angularVelocity = 0;
        }
        step = multiplyShiftRounded(wheel->angularVelocity, 0x56F, 18);
        wheel->spinAngle = (wheel->spinAngle + step) & 0xFFF;
        if (wheel->driven != 0) {
            step = multiplyShiftRounded(wheel->gearSpeedRate, 0x2222, 18);
            wheel->gearSpeed += step;
            vehicle->shiftInput += wheel->gearSpeed;
            vehicle->wheelSpeedDisplay += wheel->angularVelocity * wheel->radius;
        }
    }

    bodyContacts = 0;
    {
        ContactPoint *contact;
        for (contact = vehicle->contacts; contact < vehicle->contactsEnd; contact++) {
            advanceContactPoint(contact);
            resolveContactPointCollision(contact);
            if (contact->hasContact != 0) {
                contactFlags = 2;
                if (contact->wheel != 0) {
                    contactFlags = 1;
                }
                contact->hasContact = contactFlags;
                if (contactFlags & 2) {
                    bodyContacts += 1;
                }
            }
        }
    }

    impactCooldown = vehicle->impactSoundCooldown;
    if (impactCooldown != 0) {
        vehicle->impactSoundCooldown = (u8)(impactCooldown - 1);
    }
    previousBodyContacts = vehicle->bodyContactCount;
    if (bodyContacts < (s32)previousBodyContacts) {
        vehicle->bodyContactCount = (u8)bodyContacts;
    } else if ((s32)previousBodyContacts < bodyContacts) {
        vehicle->bodyContactCount = (u8)bodyContacts;
        if (vehicle->impactSoundCooldown == 0) {
            vehicle->impactSoundCooldown = 30;
            {
                s32 *delta = velocity;
                s32 x = vehicle->transform.t[0], px = vehicle->previousPosition[0];
                s32 y = vehicle->transform.t[1], py = vehicle->previousPosition[1];
                s32 z = vehicle->transform.t[2], pz = vehicle->previousPosition[2];
                s32 dx = x - px, dy = y - py, dz = z - pz;
                velocity[0] = dx;
                delta[1] = dy;
                delta[2] = dz;
                impactSpeed = SquareRoot0(gteVecLengthSq(delta));
            }
            nextGameRandom();
            spawnEntity(ENTITY_TRACKED_SOUND, 0x17,
                        SOUND_WITH_OWNER | SOUND_WITH_VOLUME | SOUND_VARY_PITCH, vehicle, impactSpeed * 8);
            if (vehicle->mode == 1) {
                rumblePreset = 11;
                if (impactSpeed >= 43) {
                    rumblePreset = 12;
                    if (impactSpeed >= 85) {
                        rumblePreset = 14;
                        if (impactSpeed < 128) {
                            rumblePreset = 13;
                        }
                    }
                }
                triggerPlayerRumble(vehicle->viewport, rumblePreset);
            }
        }
    }

    position = vehicle->transform.t;
    vehicle->previousPosition[0] = vehicle->transform.t[0];
    vehicle->previousPosition[1] = vehicle->transform.t[1];
    vehicle->previousPosition[2] = vehicle->transform.t[2];
    {
        s32 cx = (vehicle->contacts[7].transformed.x + vehicle->contacts[6].transformed.x +
                  vehicle->contacts[5].transformed.x + vehicle->contacts[4].transformed.x) / 4;
        s32 cy = (vehicle->contacts[7].transformed.y + vehicle->contacts[6].transformed.y +
                  vehicle->contacts[5].transformed.y + vehicle->contacts[4].transformed.y) / 4;
        s32 cz = (vehicle->contacts[7].transformed.z + vehicle->contacts[6].transformed.z +
                  vehicle->contacts[5].transformed.z + vehicle->contacts[4].transformed.z) / 4;
        fastestTrailWheel = 0;
        hardImpacts = 0;
        vehicle->transform.t[0] = cx;
        position[1] = cy;
        position[2] = cz;
    }
    {
        s16 *axis = forwardAxis;
        s32 vx = (vehicle->contacts[7].transformed.x + vehicle->contacts[6].transformed.x) - (vehicle->transform.t[0] * 2);
        s32 vy = (vehicle->contacts[7].transformed.y + vehicle->contacts[6].transformed.y) - (vehicle->transform.t[1] * 2);
        s32 vz = (vehicle->contacts[7].transformed.z + vehicle->contacts[6].transformed.z) - (vehicle->transform.t[2] * 2);
        forwardAxis[0] = vx;
        axis[1] = vy;
        axis[2] = vz;
        gteNormalizeVec16To16(axis, axis);
    }
    wheelIndex = 0;
    vehicle->transform.m[2] = forwardAxis[0];
    vehicle->transform.m[5] = forwardAxis[1];
    vehicle->transform.m[8] = forwardAxis[2];
    {
        s16 *axis = rightAxis;
        s32 vx = (vehicle->contacts[6].transformed.x + vehicle->contacts[5].transformed.x) - (vehicle->transform.t[0] * 2);
        s32 vy = (vehicle->contacts[6].transformed.y + vehicle->contacts[5].transformed.y) - (vehicle->transform.t[1] * 2);
        s32 vz = (vehicle->contacts[6].transformed.z + vehicle->contacts[5].transformed.z) - (vehicle->transform.t[2] * 2);
        rightAxis[0] = vx;
        axis[1] = vy;
        axis[2] = vz;
        gteNormalizeVec16To16(axis, axis);
    }
    gteCrossVec16Q12(&forwardAxis[0], &rightAxis[0], &upAxis[0]);
    gteNormalizeVec16To16(&upAxis[0], &upAxis[0]);
    vehicle->transform.m[1] = upAxis[0];
    vehicle->transform.m[4] = upAxis[1];
    vehicle->transform.m[7] = upAxis[2];
    gteCrossVec16Q12(&upAxis[0], &forwardAxis[0], &rightAxis[0]);
    vehicle->transform.m[0] = rightAxis[0];
    vehicle->transform.m[3] = rightAxis[1];
    vehicle->transform.m[6] = rightAxis[2];
    gteAddScaledVec16To32Q12(position, vehicle->scaledBounds.size.y, &upAxis[0], position);

    heightOffset[0] = 0;
    heightOffset[1] = (s16)((s32)(((vehicle->transform.m[4] - 0x1000) *
                                   ((s32)(vehicle->bounds.size.y - vehicle->scaledBounds.size.y) / 2)) + 0x800) >> 12);
    heightOffset[2] = 0;
    ApplyMatrix(&vehicle->transform, (const TransformAxis *)&heightOffset[0], (GteVector *)rotatedOffset);
    {
        TransformVector *delta = (TransformVector *)rotatedOffset;
        s32 x = vehicle->transform.t[0], y = position[1], z = position[2];
        x -= rotatedOffset[0];
        y -= delta->y;
        z -= delta->z;
        vehicle->transform.t[0] = x;
        position[1] = y;
        position[2] = z;
    }
    gteAddScaledVec16To32Q12(vehicle->pivot, (-vehicle->bounds.size.y) / 2, &upAxis[0], position);

    {
        VehicleContactPair *pairs = vehicle->pairs;
        do {
            ContactPoint *first = pairs[wheelIndex].first;
            ContactPoint *second = pairs[wheelIndex].second;
            TransformVector *delta = (TransformVector *)rotatedOffset;
            wheel = &vehicle->wheels[wheelIndex];
            {
                const TransformVector *end = (const TransformVector *)second->fixed;
                const TransformVector *start = (const TransformVector *)first->fixed;
                s32 x = end->x, y = end->y, z = end->z;
                s32 sx = start->x, sy = start->y, sz = start->z;
                x -= sx;
                y -= sy;
                z -= sz;
                rotatedOffset[0] = x;
                delta->y = y;
                delta->z = z;
            }
            compression = (s32)((dotVec32By16((s32 *)delta, &upAxis[0]) - pairs[wheelIndex].restLength) + 0x800) >> 12;
            if ((wheel->suspensionOffset - compression) >= 24) {
                hardImpacts += 1;
            }
            wheel->suspensionOffset = (s8)clampRange(compression, -12, 12);
            part = wheel->modelPart;
            if (part) {
                wheelContact = wheel->contact;
                if ((wheelContact->tangentSpeed > 0x400000) && (wheelContact->hasContact & 1) &&
                    (mapMaterials[wheelContact->surface].trailEnabled != 0)) {
                    SetRotMatrix(&vehicle->transform);
                    SetTransMatrix(&vehicle->transform);
                    {
                        ModelVertex *out = (ModelVertex *)trailLocal;
                        s32 lx = part->position.x;
                        s32 ly = part->position.y + wheel->radius + wheel->suspensionOffset;
                        s32 lz = part->position.z;
                        out->x = lx;
                        out->y = ly;
                        out->z = lz;
                    }
                    RotTrans((const TransformAxis *)trailLocal, (GteVector *)trailWorld, &trailFlags);
                    {
                        ModelVertex *out = (ModelVertex *)contactStep;
                        const ModelVertex *end = &wheel->contact->transformed;
                        const ModelVertex *start = &wheel->contact->previousPosition;
                        s32 x = end->x, y = end->y, z = end->z;
                        s32 sx = start->x, sy = start->y, sz = start->z;
                        x -= sx;
                        y -= sy;
                        z -= sz;
                        out->x = x;
                        out->y = y;
                        out->z = z;
                    }
                    gteCrossVec16Q12(contactStep, wheel->contact->direction, trailSide);
                    gteNormalizeVec16To16(&trailSide[0], &trailSide[0]);
                    if (!wheel->trail) {
                        wheel->trail = (MapQuad *)spawnEntity(ENTITY_WHEEL_TRAIL_QUAD, trailWorld, trailSide, (s32)wheel->width,
                                                               (s32)wheel->contact->surface);
                    } else if (approximateDistance2D(trailWorld[0] - wheel->trail->corners[0].x,
                                             trailWorld[2] - wheel->trail->corners[0].z) >= 0x101) {
                        MapQuad *previous = wheel->trail;
                        wheel->trail = (MapQuad *)spawnEntity(ENTITY_WHEEL_TRAIL_QUAD, trailWorld, trailSide, (s32)wheel->width,
                                                               (s32)wheel->contact->surface);
                        copyTrailPoint(&previous->corners[2], &wheel->trail->corners[0]);
                        copyTrailPoint(&previous->corners[3], &wheel->trail->corners[1]);
                        previous->bottomShade = wheel->trail->topShade;
                        appendWheelTrail(vehicle, previous);
                    }
                    setWheelTrailEndEdge(wheel->trail, trailWorld, trailSide, wheel->width);
                    if ((!fastestTrailWheel) ||
                        (wheel->contact->tangentSpeed > fastestTrailWheel->contact->tangentSpeed)) {
                        fastestTrailWheel = wheel;
                    }
                } else {
                    if (wheel->trail) {
                        appendWheelTrail(vehicle, wheel->trail);
                        wheel->trail = 0;
                    }
                }
                scaleVec32To32(&velocity[0], wheel->contact->velocity, 1, 12);
                contactSpeed = gteVecLength(&velocity[0]);
                if (contactSpeed >= 0x601 && (wheel->contact->hasContact & 1) &&
                    mapMaterials[wheel->contact->surface].spriteEnabled) {
                    u8 cooldown = wheel->spriteCooldown--;
                    if (cooldown == 0) {
                        if (mapMaterials[wheel->contact->surface].surfaceKind == 3) {
                            extinguishVehicleBurnEffect(vehicle);
                        }
                        SetRotMatrix(&vehicle->transform);
                        SetTransMatrix(&vehicle->transform);
                        {
                            s32 lx = part->position.x;
                            s32 ly = part->position.y + wheel->radius + wheel->suspensionOffset;
                            s32 lz = part->position.z;
                            localPos = &spriteLocal.x;
                            spriteLocal.x = lx;
                            localPos[1] = ly;
                            localPos[2] = lz;
                            RotTrans((const TransformAxis *)localPos, (GteVector *)spriteWorld, &spriteFlags);
                        }
                        spawnEntity(ENTITY_MAP_SPRITE, spriteWorld, contactSpeed, (s32)wheel->contact->surface);
                        wheel->spriteCooldown = 5;
                    }
                }
                if (contactSpeed >= 0x272 && (wheel->contact->hasContact & 1) &&
                    mapMaterials[wheel->contact->surface].movingSpriteEnabled) {
                    u8 cooldown = wheel->movingSpriteCooldown--;
                    if (cooldown == 0) {
                        SetRotMatrix(&vehicle->transform);
                        SetTransMatrix(&vehicle->transform);
                        {
                            s32 lx = part->position.x;
                            s32 ly = part->position.y + wheel->radius + wheel->suspensionOffset;
                            s32 lz = part->position.z;
                            localPos = &movingLocal.x;
                            movingLocal.x = lx;
                            localPos[1] = ly;
                            localPos[2] = lz;
                            RotTrans((const TransformAxis *)localPos, (GteVector *)movingWorld, &movingFlags);
                        }
                        spawnEntity(ENTITY_MOVING_MAP_SPRITE, movingWorld, velocity, (s32)wheel->contact->surface);
                        wheel->movingSpriteCooldown = 5;
                    }
                }
                if (contactSpeed >= 0x601 && (wheel->contact->hasContact & 1) &&
                    mapMaterials[wheel->contact->surface].fallingSpriteEnabled) {
                    u8 cooldown = wheel->fallingSpriteCooldown--;
                    if (cooldown == 0) {
                        SetRotMatrix(&vehicle->transform);
                        SetTransMatrix(&vehicle->transform);
                        {
                            s32 lx = part->position.x;
                            s32 ly = part->position.y + wheel->radius + wheel->suspensionOffset;
                            s32 lz = part->position.z;
                            localPos = &fallingLocal.x;
                            fallingLocal.x = lx;
                            localPos[1] = ly;
                            localPos[2] = lz;
                            RotTrans((const TransformAxis *)localPos, (GteVector *)fallingWorld, &fallingFlags);
                        }
                        spawnEntity(ENTITY_FALLING_MAP_SPRITE, fallingWorld, velocity, (s32)wheel->contact->surface);
                        wheel->fallingSpriteCooldown = 5;
                    }
                }
            }
            wheelIndex += 1;
        } while (wheelIndex < 4);
    }

    if ((hardImpacts >= 2) && (vehicle->transform.m[4] > 0) && (findTrackedSound(vehicle, 0x18) == 0)) {
        spawnEntity(ENTITY_TRACKED_SOUND, 0x18,
                    SOUND_WITH_OWNER | SOUND_VARY_PITCH, vehicle);
        if (vehicle->mode == 1) {
            triggerPlayerRumble(vehicle->viewport, 0x15);
        }
    }

    if (fastestTrailWheel) {
        wheel = fastestTrailWheel;
        trailContact = wheel->contact;
        trailSoundCount = mapMaterials[trailContact->surface].trailSoundCount;
        if (trailSoundCount > 0) {
            trailPitch = multiplyShiftRounded(trailContact->tangentSpeed + 0xFFC00000, 0x22, 0x12) + 0x7AA;
            trailSound = vehicle->trailSound;
            firstTrailSound = mapMaterials[wheel->contact->surface].firstTrailSound;
            if (trailSound != 0) {
                activeSound = trailSound->sound;
                if ((activeSound < firstTrailSound) || (((firstTrailSound + trailSoundCount) - 1) < activeSound)) {
                    requestEntityRemoval(trailSound);
                    vehicle->trailSound = 0;
                } else {
                    setTrackedSoundPitch(trailSound, trailPitch);
                }
                if (vehicle->trailSound == 0) {
                    goto start_trail_sound;
                }
            } else {
start_trail_sound:
                vehicle->trailSound = (TrackedSound *)spawnEntity(
                    ENTITY_TRACKED_SOUND, firstTrailSound + nextGameRandom() % trailSoundCount,
                            SOUND_WITH_OWNER | SOUND_WITH_PITCH, vehicle, trailPitch);
                if (vehicle->mode == 1) {
                    triggerPlayerRumble(vehicle->viewport, 0x12);
                }
            }
        } else if (vehicle->trailSound != 0) {
            requestEntityRemoval(vehicle->trailSound);
            vehicle->trailSound = 0;
        }
    } else {
        fadingSound = vehicle->trailSound;
        if (fadingSound != 0) {
            soundVolume = (s16)fadingSound->volume;
            if (soundVolume < 0x21) {
                requestEntityRemoval(fadingSound);
                vehicle->trailSound = 0;
            } else {
                setTrackedSoundVolume(fadingSound, soundVolume - 0x20);
            }
        }
    }

    {
        s32 total = vehicle->shiftInput;
        s32 totalSign = total >> 31;
        s32 scaled = multiplyShiftRounded((total ^ totalSign) - totalSign, vehicle->torquePerWheel, 18);
        s32 moment = vehicle->wheelSpeedDisplay;
        s32 momentSign = moment >> 31;
        s32 momentMagnitude = (moment ^ momentSign) - momentSign;
        s32 product = momentMagnitude * vehicle->driveFactor;

        vehicle->shiftInput = scaled;
        vehicle->wheelSpeedDisplay = product >> 19;
        return product >> 19;
    }
}
