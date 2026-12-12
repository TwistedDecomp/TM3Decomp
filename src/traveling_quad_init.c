#include "entity_spawn_args.h"
#include "traveling_quad.h"

/*
 * Arguments: owner, texture, transform, origin, direction, width, height and
 * lifetime in frames. The lifetime divides without a zero check, as in retail.
 */
s32 initializeTravelingQuad(TravelingQuad *quad, void *arguments) {
    EffectPosition *origin, *direction;
    s32 difference, step;

    quad->owner = NEXT_SPAWN_ARG(arguments, void *);
    quad->texture = NEXT_SPAWN_ARG(arguments, const QuadTexture *);
    quad->matrix = *NEXT_SPAWN_ARG(arguments, Matrix *);
    origin = NEXT_SPAWN_ARG(arguments, EffectPosition *);
    setEffectPosition(&quad->position, origin->x, origin->y, origin->z);
    setEffectPosition(&quad->previous, origin->x, origin->y, origin->z);
    direction = NEXT_SPAWN_ARG(arguments, EffectPosition *);
    quad->direction.x = direction->x;
    quad->direction.y = direction->y;
    quad->direction.z = direction->z;
    quad->width = NEXT_SPAWN_ARG(arguments, u32);
    quad->height = NEXT_SPAWN_ARG(arguments, u32);
    quad->lifetime = NEXT_SPAWN_ARG(arguments, u32);

    /* The larger of width and height. */
    difference = quad->width - quad->height;
    quad->initialExtent = quad->width - (difference & (difference >> 31));

    quad->age = 0;
    quad->impactStrength = 0x10000;
    entityHeaderFromPayload(quad)->collisionRadius = quad->initialExtent;
    quad->color = 0x404040;
    quad->strengthStep = 0x10000 / quad->lifetime;
    /* The same fade step for each of the three colour channels. */
    step = 64 / quad->lifetime;
    quad->fadeStep = ((u32)step << 16) | ((u32)step << 8) | (u32)step;
    return 1;
}
