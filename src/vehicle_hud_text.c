#include "font_data.h"
#include "vehicle_hud.h"

/* Small data: viewport width and height. */
u16 viewportWidth, viewportHeight;

/*
 * Draw one player's status text: speed, lives (outside elimination mode),
 * health and turbo percentages, the selected weapon's ammunition and name, a
 * third percentage, the current target's name and health, and the number of
 * opponents left. The radar contacts are drawn last and the radar frame is
 * linked into the ordering table.
 */
void drawVehicleHudText(HudFrame *frame, GpuTag *head, s32 player) {
    HudLabel label;
    VehicleVitals *vehicle = (VehicleVitals *)playerViews[player].selectedEntity;
    BattleVehicle *target;
    PlayerHud *hud;
    const char *targetName;
    s32 red, green, blue, ammo;

    if (!vehicle) {
        return;
    }
    hud = &frame->players[player];
    formatGameText(label.text, hudValueFormat, vehicle->wheelSpeedDisplay);
    if (vehicle->controls.reverseHeld) {
        red = 160;
        green = 80;
        blue = 0;
    } else {
        red = 28;
        green = 112;
        blue = 128;
    }
    drawGameText(label.text, &hudSmallFont, 28, viewportHeight - 24, (TextFrame *)frame, head,
                  TEXT_ALIGN_RIGHT | TEXT_SHADOW | TEXT_COLOR, red, green, blue, 1, 1);
    if (!gBattleState.eliminationMode) {
        formatGameText(label.text, hudValueFormat, gBattleState.participants[player].lives);
        drawGameText(label.text, &hudSmallFont, 28, viewportHeight - 48, (TextFrame *)frame, head,
                      TEXT_ALIGN_RIGHT | TEXT_SHADOW | TEXT_COLOR, 128, 128, 0, 1, 1);
    }
    formatGameText(label.text, hudValueFormat, hudPercentage(vehicle->health, vehicle->maxHealth));
    drawGameText(label.text, &hudSmallFont, 28, viewportHeight - 40, (TextFrame *)frame, head,
                  TEXT_ALIGN_RIGHT | TEXT_SHADOW | TEXT_COLOR, 64, 128, 0, 1, 1);
    formatGameText(label.text, hudValueFormat, hudPercentage(vehicle->turboEnergy, vehicle->maxTurboEnergy));
    drawGameText(label.text, &hudSmallFont, 28, viewportHeight - 32, (TextFrame *)frame, head,
                  TEXT_ALIGN_RIGHT | TEXT_SHADOW, 1, 1);

    ammo = ((VehicleArsenal *)vehicle)->slots[vehicle->controls.selectedWeapon].ammo;
    if (ammo) {
        if (ammo > 0) {
            formatGameText(label.text, hudValueFormat, ammo);
            drawGameText(label.text, &hudSmallFont, viewportWidth - 16, viewportHeight - 32, (TextFrame *)frame, head,
                          TEXT_ALIGN_RIGHT | TEXT_SHADOW, 1, 1);
        }
        if (hasActiveDetonableWeapon((VehicleArsenal *)vehicle)) {
            if (getBattleFrameNumber() & 16) {
                __builtin_memcpy(label.text, hudDetonateText, sizeof(hudDetonateText)); /* DETONATE */
            } else {
                __builtin_memcpy(label.text, hudSpaceText, sizeof(hudSpaceText)); /* space */
            }
        } else {
            formatGameText(label.text, hudStringFormat, weaponDefinitions[vehicle->controls.selectedWeapon].shortName);
        }
    } else {
        formatGameText(label.text, hudEmptyText);
    }
    drawGameText(label.text, &hudSmallFont, viewportWidth - 16, viewportHeight - 24, (TextFrame *)frame, head,
                  TEXT_ALIGN_RIGHT | TEXT_SHADOW, 1, 1);
    formatGameText(label.text, hudValueFormat, hudPercentage(vehicle->specialEnergy, vehicle->maxSpecialEnergy));
    drawGameText(label.text, &hudSmallFont, viewportWidth - 16, viewportHeight - 40, (TextFrame *)frame, head,
                  TEXT_ALIGN_RIGHT | TEXT_SHADOW | TEXT_COLOR, 80, 80, 128, 1, 1);

    target = vehicle->currentTarget;
    if (!isBattleVehicleRegistered(target)) {
        target = 0;
    }
    if (!target) {
        targetName = hudNoTargetText;
    } else {
        VehicleVitals *targetVitals = (VehicleVitals *)target;
        targetName = vehicleRosterNames[targetVitals->character];
        formatGameText(label.text, hudValueFormat, hudPercentage(targetVitals->health, targetVitals->maxHealth));
        drawGameText(label.text, &hudSmallFont, 28, 32, (TextFrame *)frame, head,
                      TEXT_ALIGN_RIGHT | TEXT_SHADOW | TEXT_COLOR, 64, 128, 0, 1, 1);
    }
    drawGameText(targetName, &hudSmallFont, 16, 24, (TextFrame *)frame, head,
                  TEXT_SHADOW, 1, 1);
    formatGameText(label.text, hudValueFormat, countBattleOpponents(player));
    drawGameText(label.text, &hudSmallFont, 28, 40, (TextFrame *)frame, head,
                  TEXT_ALIGN_RIGHT | TEXT_SHADOW, 1, 1);

    drawVehicleRadarContacts((BattleVehicle *)vehicle, target, hud, head);
    gpuLinkPacket(head, &hud->radarTiles[8].tag);
}
