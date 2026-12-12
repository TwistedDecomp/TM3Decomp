#include "vehicle_weapons.h"
#include "vehicle_special_sound.h"
#include "common.h"


/* Variant 12 (THUMPER): spawn 15-tick traveling wave quad emitter (kind 0x1E) + sound. */
void fireSonicWaveSpecial(u8 *p) {
    spawnEntity(ENTITY_TRAVELING_QUAD_EMITTER, p, 0xF, 0xF);
    spawnVehicleSpecialSound((VehicleVitals *)p, 0x4B0);
}
