#include "map_quad.h"
#include "entity_storage.h"
#include "entity_spawn_args.h"

s32 initializeWheelTrailQuad(MapQuad *quad, void *arguments) {
    const s32 *position;
    const s16 *axis;
    s32 width, variant;
    s32 shade;

    position = NEXT_SPAWN_ARG(arguments, const s32 *);
    axis = NEXT_SPAWN_ARG(arguments, const s16 *);
    width = NEXT_SPAWN_ARG(arguments, s32);
    variant = NEXT_SPAWN_ARG(arguments, s32);
    setWheelTrailStartEdge(quad, position, axis, width);

    quad->corners[2] = quad->corners[0];
    quad->corners[3] = quad->corners[1];
    quad->next = 0;
    shade = sampleMapShade(position[0], position[2]) * 17;
    quad->topShade = shade;
    quad->bottomShade = shade;
    quad->variant = variant;

    {
        s32 x = position[0];
        s32 y = position[1];
        s32 z = position[2];
        s16 *world = entityHeaderFromPayload(quad)->position;
        world[0] = x;
        world[1] = y;
        world[2] = z;
        /* The dispatcher rejects the spawn when this full-width coordinate is zero. */
        return x;
    }
}
