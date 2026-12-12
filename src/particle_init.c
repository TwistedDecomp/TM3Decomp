#include "map_collision.h"
#include "game_random.h"
#include "entity_storage.h"
#include "entity_spawn_args.h"
#include "effect_position.h"
#include "particle_effect.h"
#include "identity_rotation.h"

static inline s32 signedRandomComponent(void) {
    u32 value = nextGameRandom();
    return (s16)((value << 15) | value);
}

s32 initializeParticleTriangles(ParticleEffect *effect, void *arguments) {
    EntityHeader *header = entityHeaderFromPayload(effect);
    const EffectPosition *origin;
    const u8 *size;
    const u32 *color;
    s32 i;

    origin = NEXT_SPAWN_ARG(arguments, const EffectPosition *);
    size = NEXT_SPAWN_ARG(arguments, const u8 *);
    color = NEXT_SPAWN_ARG(arguments, const u32 *);

    setEffectPosition((EffectPosition *)header->position, origin->x, origin->y, origin->z);
    effect->size = *size;
    for (i = 0; i < 12; i++) {
        s16 z;

        SET_IDENTITY_ROTATION(&effect->particles[i].matrix);
        effect->particles[i].matrix.transform.t[0] = origin->x;
        effect->particles[i].matrix.transform.t[1] = origin->y;
        effect->particles[i].matrix.transform.t[2] = origin->z;
        effect->particles[i].velocity[0] = signedRandomComponent() * 2;
        effect->particles[i].velocity[1] = -(s16)nextGameRandom();
        z = signedRandomComponent();
        effect->particles[i].velocity[2] = z * 2;
        effect->particles[i].angularVelocity = z % 16;
        effect->particles[i].angle = 0;
    }
    effect->groundY = (u32)findMapGroundHeight(origin->x, origin->z) + 32;
    effect->color = *color;
    return 1;
}
