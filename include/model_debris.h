#ifndef TM3_MODEL_DEBRIS_H
#define TM3_MODEL_DEBRIS_H

#include "effect_position.h"
#include "entity_storage.h"
#include "debris_motion.h"
#include "model_parts.h"

typedef struct {
    DebrisMotion motion;
    ModelPart *part;
    ModelFace *faces;
    ModelVertex *vertices;
} ModelDebris;

#endif
