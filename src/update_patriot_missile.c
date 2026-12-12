#include "projectile_tuning.h"
#include "vehicle_projectile.h"


/* Flight consumes the previous damage value before this tick's age adjustment. */
void updatePatriotMissile(VehicleEffect *missile) {
    s16 *baseDamage;
    u32 scaled;

    updateHomingProjectile(missile);
    baseDamage = &projectileBaseDamage[missile->variant];
    scaled = (s32)*baseDamage * (missile->age << 12);
    scaled /= missile->duration;
    missile->damage = (u16)*baseDamage + ((scaled + 0x800) >> 12);
}
