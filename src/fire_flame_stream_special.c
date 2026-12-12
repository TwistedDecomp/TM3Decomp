#include "vehicle_weapons.h"
#include "vehicle_special_sound.h"
#include "entity_dispatch.h"

/* Variant 3 (FIRESTARTER): spawn 30-tick flame emitter (kind 0x13) + vehicle sound. */
void fireFlameStreamSpecial(u8 *p) {
    spawnEntity(ENTITY_FLAME_EMITTER, p, 0x1E, 0xF);
    spawnVehicleSpecialSound((VehicleVitals *)p, 0x514);
}
