#ifndef TM3_VEHICLE_HUD_H
#define TM3_VEHICLE_HUD_H

#include "game_random.h"
#include "battle_state.h"
#include "battle_vehicle.h"
#include "hud_frame.h"
#include "font_data.h"
#include "player_view.h"
#include "text_render.h"
#include "vehicle_health.h"
#include "vehicle_weapons.h"

extern const char *vehicleRosterNames[];
extern const char hudNoTargetText[];
extern char hudValueFormat[], hudStringFormat[];
/* "EMPTY". Declared without a size: retail builds its address with lui and
   addiu, which the compiler does only when it cannot treat it as small data. */
extern char hudEmptyText[];
extern const char hudDetonateText[9] __attribute__((aligned(4)));
extern char hudSpaceText[2] __attribute__((aligned(2)));
extern u16 viewportWidth, viewportHeight;

extern s32 formatGameText(char *dst, const char *format, ...);
extern void drawVehicleRadarContacts(BattleVehicle *viewer, BattleVehicle *target, PlayerHud *hud, GpuTag *head);

static inline s32 hudPercentage(s32 value, s32 capacity) {
    return (s32)((u32)value * 99) / capacity;
}


typedef struct {
    char text[32] __attribute__((aligned(4)));
} HudLabel;

static inline void weaponLabel(HudLabel *label, VehicleVitals *vehicle) {
    if (hasActiveDetonableWeapon((VehicleArsenal *)vehicle)) {
        if (getBattleFrameNumber() & 16) {
            __builtin_memcpy(label->text, hudDetonateText, sizeof(hudDetonateText)); /* DETONATE */
        } else {
            __builtin_memcpy(label->text, hudSpaceText, sizeof(hudSpaceText)); /* space */
        }
    } else {
        formatGameText(label->text, hudStringFormat, weaponDefinitions[vehicle->controls.selectedWeapon].shortName);
    }
}

#endif
