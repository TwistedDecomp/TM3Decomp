#include "entity_spawn_args.h"
#include "model_debris.h"
#include "pivot_rotation.h"
#include "debris_motion.h"

s32 initModelDebris(struct Entity *payload, void *arguments) {
    ModelDebris *debris = (ModelDebris *)payload;
    TransformAxis axis;
    const GteVector *position = NEXT_SPAWN_ARG(arguments, GteVector *);
    const GteVector *velocity = NEXT_SPAWN_ARG(arguments, GteVector *);
    const Matrix *transform = NEXT_SPAWN_ARG(arguments, Matrix *);

    initializeDebrisMotion(&debris->motion, position->component[0], position->component[1],
                           position->component[2], velocity);
    debris->motion.transform = *transform;
    debris->motion.transform.t[0] = debris->motion.position.x;
    debris->motion.transform.t[1] = debris->motion.position.y;
    debris->motion.transform.t[2] = debris->motion.position.z;

    randomDebrisAxis(&axis);
    buildAxisAngleRotation(&axis.x, nextGameRandom() % 409, &debris->motion.spin);
    debris->motion.collisionTicks = nextGameRandom() % 4 + 1;
    debris->part = NEXT_SPAWN_ARG(arguments, ModelPart *);
    debris->faces = NEXT_SPAWN_ARG(arguments, ModelFace *);
    debris->vertices = NEXT_SPAWN_ARG(arguments, ModelVertex *);
    return 1;
}
