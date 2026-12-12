#include "entity_storage.h"
#include "effect_position.h"
#include "part_matrix.h"

void *entityInFrontXZ(PartMatrix *matrix, u8 *entity) {
    EffectPosition forward, position, offset;
    EffectPosition *destination;
    EffectPosition *source = (EffectPosition *)entityHeaderFromPayload(entity)->position;

    destination = &position;
    setEffectPosition(&forward, matrix->rotation[0][2], matrix->rotation[1][2],
                      matrix->rotation[2][2]);
    setEffectPosition(destination, source->x, source->y, source->z);

    offset.x = position.x - matrix->translation.x;
    offset.y = position.y - matrix->translation.y;
    offset.z = position.z - matrix->translation.z;
    if (offset.x * forward.x + offset.z * forward.z > 0) {
        return entity;
    }
    return 0;
}
