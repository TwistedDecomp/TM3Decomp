#include "gte_vector.h"
#include "entity_storage.h"
#include "textured_quad_effect.h"

static inline void subtractCorners(s32 *out, const MapVertex *first, const MapVertex *second) {
    s32 x = first->x, y = first->y, z = first->z;
    s32 bx = second->x, by = second->y, bz = second->z;

    x -= bx;
    y -= by;
    z -= bz;
    out[0] = x;
    out[1] = y;
    out[2] = z;
}

s32 initTexturedQuadEffect(struct Entity *entity, void *arguments) {
    s32 edge[3];
    TexturedQuadPlacement *parameters = *(TexturedQuadPlacement **)arguments;
    QuadEffect *quad = (QuadEffect *)entity;
    EffectPosition *world = (EffectPosition *)entityHeaderFromPayload(entity)->position;
    MapVertex *corners = parameters->corners;

    setEffectPosition(world, parameters->placement.position.x,
                      parameters->placement.position.y, parameters->placement.position.z);
    subtractCorners(edge, &corners[1], &corners[0]);
    quad->width = gteVecLength(edge);
    subtractCorners(edge, &corners[2], &corners[0]);
    quad->height = gteVecLength(edge);
    quad->corners = corners;
    quad->texture = parameters->texture;
    quad->blend = parameters->blend;
    quad->mode = parameters->mode;
    quad->color = parameters->color;
    quad->phaseStep = parameters->phaseStep;
    quad->phase = 0;
    return 1;
}
