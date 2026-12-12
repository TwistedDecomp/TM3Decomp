#include "psyq_matrix.h"
#include "font_data.h"
#include "vehicle_hud.h"
#include "terrain_geometry.h"
#include "effect_matrix.h"

/* Small data: viewport width/height and HUD weapon-preview spin angle. */
u16 viewportWidth, viewportHeight;
s32 hudWeaponRotationAngle;
/* "EMPTY", copied here as an aligned six-byte block. */
extern char hudEmptyText[6] __attribute__((aligned(4)));
extern Matrix hudWeaponScale;

extern void ReadGeomOffset(s32 *x, s32 *y);
extern void SetGeomOffset(s32 x, s32 y);

#define LINK_ICON(head, icon) \
    (gpuLinkPacket(head, &(icon).sprite.tag), gpuLinkPacket(head, (GpuTag *)&(icon).drawMode))

/* Stock LIBGPU setXYWH, setRGB0, and setSemiTrans packet macros. */
#define SET_XYWH(bar, _x, _y, _w, _h) \
    ((bar).vertex[0].screen.xy.x = (_x), (bar).vertex[0].screen.xy.y = (_y), \
     (bar).vertex[1].screen.xy.x = (_x) + (_w), (bar).vertex[1].screen.xy.y = (_y), \
     (bar).vertex[2].screen.xy.x = (_x), (bar).vertex[2].screen.xy.y = (_y) + (_h), \
     (bar).vertex[3].screen.xy.x = (_x) + (_w), (bar).vertex[3].screen.xy.y = (_y) + (_h))

#define SET_RGB0(p, r, g, b) ((p)->red = (r), (p)->green = (g), (p)->blue = (b))
#define SET_SEMI_TRANS(p, abe) ((abe) ? ((p)->code |= 2) : ((p)->code &= ~2))

/*
 * Draw one player's full graphical HUD: speedometer, selected weapon name,
 * ammo count and rotating 3D model, right-side special/charge bar, turbo
 * percentage, health bar, remaining lives indicators, radar contacts, target
 * name/health bar, and remaining opponent count.
 */
void drawVehicleHud(HudFrame *frame, GpuTag *head, s32 player) {
    HudLabel label;
    VehicleVitals *vehicle, *target;
    PlayerHud *hud;
    s32 ammo, red, green, blue, width, height, i;
    const char *targetName;

    if (gBattleState.battleMode) {
        return;
    }
    if (gBattleState.playbackMode == 3 &&
        (gBattleState.participants[player].settings.abbreviatedDisplay || gBattleState.viewportCount >= 3)) {
        drawVehicleHudText(frame, head, player);
        return;
    }
    drawHudMessagePanel(player, frame, head);
    vehicle = (VehicleVitals *)playerViews[player].selectedEntity;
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
    drawGameText(label.text, &hudDigitFont, 53, viewportHeight - 36, (TextFrame *)frame, head,
                  TEXT_ALIGN_RIGHT | TEXT_COLOR, red, green, blue);
    ammo = ((VehicleArsenal *)vehicle)->slots[vehicle->controls.selectedWeapon].ammo;
    if (ammo) {
        if (ammo > 0) {
            formatGameText(label.text, hudValueFormat, ammo);
            drawGameText(label.text, &hudSmallFont, viewportWidth - 61, viewportHeight - 35,
                          (TextFrame *)frame, head, TEXT_CENTER_X);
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
        {
            Matrix transform;
            s32 oldX, oldY;
            u8 *cursor;
            const TerrainModel *model;

            PushMatrix();
            ReadGeomOffset(&oldX, &oldY);
            SetGeomOffset(viewportWidth - 35, viewportHeight - 39);
            setRotationMatrixY(hudWeaponRotationAngle, &transform);
            transform.t[0] = 0;
            transform.t[1] = 0;
            transform.t[2] = 0;
            CompMatrix(&transform, &hudWeaponScale, &transform);
            SetRotMatrix(&transform);
            SetTransMatrix(&transform);
            cursor = hud->reserved80;
            model = &terrainGeometry->models[weaponDefinitions[vehicle->controls.selectedWeapon].hudModelIndex];
            drawTerrainGouraudModel(model, terrainGeometry->polygons, terrainGeometry->vertices,
                          head, &cursor, hud->reserved80 + sizeof(hud->reserved80));
            SetGeomOffset(oldX, oldY);
            PopMatrix();
        }
    } else {
        __builtin_memcpy(label.text, hudEmptyText, sizeof(hudEmptyText));
    }
    drawGameText(label.text, &hudSmallFont, viewportWidth - 39, viewportHeight - 22, (TextFrame *)frame, head,
                  TEXT_CENTER_X);

    LINK_ICON(head, hud->rightBar.icon);
    height = (s32)((u32)vehicle->specialEnergy * 25) / vehicle->maxSpecialEnergy;
    SET_XYWH(hud->rightBar.bar, (viewportWidth - 20) + 3, (viewportHeight - 28) - height, 4, height);
    gpuLinkPacket(head, &hud->rightBar.bar.tag);
    if (vehicle->mode == 1) {
        formatGameText(label.text, hudValueFormat, hudPercentage(vehicle->turboEnergy, vehicle->maxTurboEnergy));
        drawGameText(label.text, &hudSmallFont, 72, viewportHeight - 22, (TextFrame *)frame, head,
                      TEXT_CENTER_X);
    }
    LINK_ICON(head, hud->leftBar.icon);
    width = (s32)((u32)vehicle->health * 48) / vehicle->maxHealth;
    SET_XYWH(hud->leftBar.bar, 13, (viewportHeight - 24) + 3, width, 6);
    gpuLinkPacket(head, &hud->leftBar.bar.tag);
    for (i = 0; i < gBattleState.participants[player].lives; i++) {
        SET_RGB0(&hud->indicators[i], 192, 192, 0);
        SET_SEMI_TRANS(&hud->indicators[i], 0);
        gpuLinkPacket(head, &hud->indicators[i].tag);
    }
    for (; i < 2; i++) {
        SET_RGB0(&hud->indicators[i], 0, 0, 0);
        SET_SEMI_TRANS(&hud->indicators[i], 1);
        gpuLinkPacket(head, &hud->indicators[i].tag);
    }

    target = (VehicleVitals *)vehicle->currentTarget;
    if (!isBattleVehicleRegistered(target)) {
        target = 0;
    }
    drawVehicleRadarContacts((BattleVehicle *)vehicle, (BattleVehicle *)target, hud, head);
    if (!target) {
        targetName = hudNoTargetText;
    } else {
        targetName = vehicleRosterNames[target->character];
    }
    drawGameText(targetName, &hudSmallFont, 54, 16, (TextFrame *)frame, head,
                  TEXT_CENTER_X | TEXT_SHADOW, 1, 1);
    formatGameText(label.text, hudValueFormat, countBattleOpponents(player));
    drawGameText(label.text, &hudSmallFont, 66, 39, (TextFrame *)frame, head, TEXT_CENTER_X);
    LINK_ICON(head, hud->radarIcon);
    if (target) {
        width = (s32)((u32)target->health * 77) / target->maxHealth;
        SET_XYWH(hud->radarBar, 14, 15, width, 7);
        gpuLinkPacket(head, &hud->radarBar.tag);
    }
}
