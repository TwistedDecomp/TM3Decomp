/*
 * Companion runtime-initialized weapon & vehicle-special tables (5 x 64 B = 320 B
 * in runtime .bss / post-t_size zero tail; 0 initialized on-disk data bytes).
 *
 * All five arrays live in the retail .bss region (0x80089D08..0x800D8CC8), are
 * zeroed by __SN_ENTRY_POINT on boot, and are populated at runtime by
 * initializeWeaponTables (src/weapon_tables_init.c:673-758):
 *   - vehicleSpecialCooldowns      @ 0x8008A530 (64 B): Q12 seconds per variant
 *       (0x1000 for all variants except variant 8 OUTLAW = 0x4000).
 *       Read by fireSelectedWeapon (src/fire_selected_weapon.c:12).
 *   - vehicleSpecialStartingAmmo   @ 0x8008A6D8 (64 B): initial slot 15 ammo
 *       (2 for all 16 variants; mode != 1 vehicles receive -1 / infinite).
 *       Read by initializeVehicleWeapons (src/vehicle_weapons.c:35).
 *   - vehicleSpecialMaxAmmo        @ 0x8008A850 (64 B): special ammo regen cap
 *       (3 for Auger/Mr. Grimm; 4 for Firestarter/Hammerhead/Thumper; 5 others).
 *       Read by updateSpecialWeaponRegen (src/update_special_weapon_regen.c:18).
 *   - vehicleSpecialRegenIntervals @ 0x8008A8C0 (64 B): Q12 seconds per variant
 *       (0x1E000..0x3C000, i.e., 30s..60s).
 *       Read by initializeVehicleWeapons (src/vehicle_weapons.c:47) AND mutated
 *       in place to 0x1000 (1s) for all 16 variants when option 9
 *       (`isCheatEnabled(CHEAT_FAST_SPECIAL_REGEN)`) is enabled (src/vehicle_weapons.c:54-58).
 *   - weaponSlotCooldowns          @ 0x8008A9D8 (64 B): Q12 seconds for slots
 *       0..14 (0x1000 except slot 7 Speed Missile = 820; slot 15 uses
 *       vehicleSpecialCooldowns). Read by fireSelectedWeapon.
 *
 * Each table is emitted into its own writable section so the linker places it at
 * its exact retail address while keeping all five mutable at runtime.
 */
#include "weapon_runtime_tables.h"

s32 vehicleSpecialCooldowns[16]
    __attribute__((section(".sdata.vehicleSpecialCooldowns"))) = { 0 };

s32 vehicleSpecialStartingAmmo[16]
    __attribute__((section(".sdata.vehicleSpecialStartingAmmo"))) = { 0 };

u32 vehicleSpecialMaxAmmo[16]
    __attribute__((section(".sdata.vehicleSpecialMaxAmmo"))) = { 0 };

s32 vehicleSpecialRegenIntervals[16]
    __attribute__((section(".sdata.vehicleSpecialRegenIntervals"))) = { 0 };

s32 weaponSlotCooldowns[16]
    __attribute__((section(".sdata.weaponSlotCooldowns"))) = { 0 };
