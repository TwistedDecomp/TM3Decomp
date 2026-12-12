#include "model_parts.h"

ModelPart *findVehicleModelPart(PartModel *model, s32 detail, s32 kind) {
    s32 index;

    for (index = 0; index < model->lists[detail]->count; index++) {
        if (model->lists[detail]->parts[index].kind == kind) {
            return &model->lists[detail]->parts[index];
        }
    }
    return 0;
}
