#include "vehicle_health.h"

void updateVehicleDamageAppearance(VehicleVitals *entity) {
    s32 progress;

    progress = (entity->health << 12) / entity->maxHealth;
    if (progress < 0x800) {
        setVehicleGeometry(entity, DAMAGED_GEOMETRY);
    } else {
        setVehicleGeometry(entity, MODEL_GEOMETRY);
    }
    /* Clamp 12-bit fixed-point progress to [0x400, 0xC00] before scaling. */
    {
        s32 t = progress - 0x400;
        progress -= t & (t >> 31);
    }
    {
        s32 t = progress - 0xC00;
        t &= (t >> 31);
        t += 0x800;
        entity->renderShadeAdjustment = t << 1;
    }
}
