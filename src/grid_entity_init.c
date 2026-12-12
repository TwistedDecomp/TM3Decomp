#include "grid_entity.h"
#include "identity_rotation.h"

GridEntity *radarGridEntity;

static inline s32 clampMin(s32 value, s32 minimum) {
    s32 difference = (s32)((u32)minimum - (u32)value);
    return (s32)((u32)minimum - (u32)(difference & (difference >> 31)));
}

s32 initializeGridEntity(GridEntity *grid, GridEntityConfig **arguments) {
    grid->config = *arguments;
    SET_IDENTITY_ROTATION(&grid->matrix);
    grid->matrix.transform.t[0] = grid->config->position.x;
    grid->matrix.transform.t[1] = grid->config->position.y;
    grid->matrix.transform.t[2] = grid->config->position.z;

    {
        s32 minHeight = -0x7800;
        grid->lowerHeight = clampMin(grid->matrix.transform.t[1] - 0x1000, minHeight);
    }
    setEffectPosition((EffectPosition *)entityHeaderFromPayload(grid)->position,
                      grid->matrix.transform.t[0],
                      grid->matrix.transform.t[1],
                      grid->matrix.transform.t[2]);
    setEffectPosition(&grid->initialPosition,
                      grid->matrix.transform.t[0],
                      grid->matrix.transform.t[1],
                      grid->matrix.transform.t[2]);

    grid->age = 0;
    grid->hitPoints = grid->config->initialHitPoints;
    if (!grid->hitPoints || grid->hitPoints == 0xFF) {
        grid->hitPoints = 0xFF;
        entityHeaderFromPayload(grid)->collisionRadius = 0;
    } else {
        entityHeaderFromPayload(grid)->collisionRadius = (grid->config->magnitude * 3 * 1024 + 0x800) >> 12;
    }
    if (grid->config->mode == 1)
        radarGridEntity = grid;
    return 1;
}
