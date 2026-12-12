#include "entity_spawn.h"
#include "cheat_codes.h"
#include "ground_area_effect.h"
#include "gte_rotation.h"
#include "tracked_sound.h"

static inline s32 colorComponent(s16 component) {
    s32 value = component;
    s32 sign = value >> 31;
    s32 magnitude = (value ^ sign) - sign;
    return (magnitude - 1) / 16;
}

static inline void scaleRotationRow(GroundAreaEffect *effect, s32 first) {
    s16 *m = effect->matrix.transform.m;
    m[first] = (m[first] * effect->scale + 0x800) >> 12;
    m[first + 1] = (m[first + 1] * effect->scale + 0x800) >> 12;
    m[first + 2] = (m[first + 2] * effect->scale + 0x800) >> 12;
}

void updateGroundAreaEffect(GroundAreaEffect *effect) {
    Matrix *matrix = &effect->matrix.transform;
    RotationAngles angles;
    RotationAngles *rotation;
    s32 limit, increment;
    s16 yaw;

    if (effect->rotationSpeed < 0x200000)
        effect->rotationSpeed += 0x4000;
    yaw = effect->rotationY;
    rotation = &angles;
    angles.x = 0;
    rotation->z = 0;
    rotation->y = yaw;
    RotMatrix(rotation, matrix);
    effect->rotationY += (effect->rotationSpeed + 0x800) >> 12;
    if (effect->rotationY > 0x1000)
        effect->rotationY -= 0x1000;
    angles.x = colorComponent(matrix->m[2]);
    angles.z = colorComponent(matrix->m[8]);
    effect->color = ((u32)angles.x << 16) | ((u32)angles.z << 8);
    scaleRotationRow(effect, 0);
    scaleRotationRow(effect, 3);
    scaleRotationRow(effect, 6);

    if (++effect->age >= 181) {
        releaseCollisionCorners(&effect->cornerEffects);
        requestEntityRemoval(effect);
        return;
    }
    if (effect->scale < 0x7F80)
        effect->scale += 128;
    clearAreaContactHistory(&effect->cornerEffects.contactHistory);
    if (isCheatEnabled(CHEAT_STRONG_VORTEX)) {
        limit = 19998;
        increment = 80;
    } else {
        limit = 9999;
        increment = 40;
    }
    if (effect->pitch < limit) {
        TrackedSound *object;
        effect->pitch += increment;
        object = findTrackedSound(effect, effect->soundIndex);
        if (object)
            setTrackedSoundPitch(object, effect->pitch);
    }
}
