#include "asset_slot.h"
#include "model_vertex_sum.h"
#include "vehicle_render.h"

/* The vehicle spawn path registers the car asset before loading its model. */
void loadVehicleModel(RenderVehicle *vehicle) {
    u8 *asset;
    s32 index, level, partIndex;

    for (index = 0; index < CAR_ASSET_SLOT_COUNT; index++) {
        if (carAssetSlots[index].character == vehicle->base.character) {
            asset = (u8 *)carAssetSlots[index].car;
            break;
        }
    }
    switch (vehicle->base.character) {
    case 0:  vehicle->base.partMatrix = augerPartMatrix; break;
    case 1:  vehicle->base.partMatrix = axelPartMatrix; break;
    case 3:  vehicle->base.partMatrix = firestarterPartMatrix; break;
    case 5:  vehicle->base.partMatrix = grimmPartMatrix; break;
    case 7:  vehicle->base.partMatrix = minionPartMatrix; break;
    case 8:  vehicle->base.partMatrix = outlawPartMatrix; break;
    case 11: vehicle->base.partMatrix = sweetToothPartMatrix; break;
    case 14: vehicle->base.partMatrix = darksidePartMatrix; break;
    default: vehicle->base.partMatrix = 0; break;
    }
    vehicle->base.renderShadeAdjustment = 0xC00;
    vehicle->base.geometryIndex = 0;

    for (level = 0; level < CAR_DETAIL_COUNT; level++) {
        s32 selected = level;
        CarModelSection *section;
        PartList *list;
        ModelFace *faces;

        while (((s32 *)asset)[selected + CAR_MODEL_HIGH] == ((s32 *)asset)[selected + CAR_MODEL_MEDIUM]) {
            selected--;
        }
        section = (CarModelSection *)((u32)((s32 *)asset)[selected + CAR_MODEL_HIGH] + (u32)asset);
        list = (PartList *)((u8 *)section + section->partListOffset);
        vehicle->base.model.lists[level] = list;
        faces = (ModelFace *)&list->parts[list->count];
        vehicle->base.model.faces[level] = faces;
        vehicle->base.model.vertices[level] = (ModelVertex *)(faces + vehicle->base.model.lists[level]->faceCount);
        vehicle->base.model.partOrders[level] = (u8 *)section + section->partOrderOffset;

        for (partIndex = 0; partIndex < vehicle->base.model.lists[level]->count; partIndex++) {
            ModelPart *part = &vehicle->base.model.lists[level]->parts[partIndex];
            if (!part->usePartPosition) {
                ModelPoint *position;
                s32 mesh;
                /* Only the normal geometry contributes to the part center. */
                mesh = MODEL_GEOMETRY;
                position = &part->position;
                for (; mesh < DAMAGED_GEOMETRY; mesh++) {
                    ModelGeometryRange *range = &part->geometry[mesh];
                    ModelVertex *vertex;
                    GteVector sum;
                    s32 i;
                    sum.component[0] = 0;
                    sum.component[1] = 0;
                    sum.component[2] = 0;
                    vertex = vehicle->base.model.vertices[level] + range->firstVertex;
                    for (i = 0; i < part->geometry[mesh].vertexCount; i++) {
                        addModelVertex(&sum, &sum, &vertex[i]);
                    }
                    {
                        s32 x = sum.component[0] / range->vertexCount;
                        s32 y = sum.component[1];
                        s32 z = sum.component[2];
                        sum.component[0] = x;
                        y /= range->vertexCount;
                        sum.component[1] = y;
                        z /= range->vertexCount;
                        sum.component[2] = z;
                        part->position.x = x;
                        position->y = y;
                        position->z = z;
                    }
                }
            }
        }
    }
}
