#include "entity_storage.h"
#include "vehicle_transform_trigger.h"

static inline void copyPosition(EffectPosition *out, const EffectPosition *in) {
    s32 x = in->x;
    s32 y = in->y;
    s32 z = in->z;

    out->x = x;
    out->y = y;
    out->z = z;
}

s32 initializeVehicleTransformTrigger(struct Entity *entity, void *arguments) {
    VehicleTransformTriggerPlacement *parameters = *(VehicleTransformTriggerPlacement **)arguments;
    EntityHeader *header = entityHeaderFromPayload(entity);
    VehicleTransformTrigger *effect = (VehicleTransformTrigger *)entity;
    EffectPosition *world = (EffectPosition *)header->position;

    setEffectPosition(world, parameters->origin.position.x, parameters->origin.position.y,
                      parameters->origin.position.z);
    header->collisionRadius = parameters->collisionRadius;
    copyPosition(&effect->destination, &parameters->destination.position);
    copyPosition(&effect->forward.position, &parameters->forward.position);
    effect->field07 = 0;
    return 1;
}
