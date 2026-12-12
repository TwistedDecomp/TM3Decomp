#ifndef TM3_VEHICLE_TRANSFORM_TRIGGER_H
#define TM3_VEHICLE_TRANSFORM_TRIGGER_H

#include "effect_position.h"

typedef struct {
    EffectPosition destination;
    u8 reserved06, field07;
    EffectOffset forward;
} VehicleTransformTrigger;

typedef struct {
    u16 field00, collisionRadius;
    EffectOffset origin, destination, forward;
} VehicleTransformTriggerPlacement;

#endif
