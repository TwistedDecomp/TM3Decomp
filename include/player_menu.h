#ifndef TM3_PLAYER_MENU_H
#define TM3_PLAYER_MENU_H

#include "common.h"

struct ControllerLegend;
typedef void MenuDrawFunction(u8 *renderBuffer, s32 labelEndX, s32 rowY);
typedef struct Menu Menu;
typedef struct {
    const char *label;
    Menu *target;
    const struct ControllerLegend *instructions;
    void (*updateSelected)(void);
    s32 drawWhenInactive;
    MenuDrawFunction *draw;
    s32 (*isSelectable)(void);
} MenuEntry;

struct Menu {
    const char *title;
    s16 top, entryX, entryY;
    u8 entrySpacing, reservedB;
    Menu *parent;
    void (*update)(void);
    u8 count;
    s8 selected;
    u8 reserved16[2];
    MenuEntry entries[0];
};

#define activeFrontEndMenu D_80089A0C
#define menuPlayerIndex D_80089A14
#define menuOpponentIndex D_80089A18
#define frontEndExitTarget D_800D3508
extern Menu frontEndExitTarget;
extern Menu *activeFrontEndMenu;
extern s32 menuPlayerIndex, menuOpponentIndex;

void updateFrontEndMenu(void);
MenuDrawFunction drawAbbreviatedDisplayChoice;
MenuDrawFunction drawAllyVehicleChoice;
MenuDrawFunction drawCardBlockMenu;
MenuDrawFunction drawCardSaveWarnings;
MenuDrawFunction drawControllerBindings;
MenuDrawFunction drawCpuAllyChoice;
MenuDrawFunction drawCpuCarCountMenu;
MenuDrawFunction drawDifficultyChoice;
MenuDrawFunction drawDitherChoice;
MenuDrawFunction drawGameTypeChoice;
MenuDrawFunction drawInGameMenuChoice;
MenuDrawFunction drawLevelPreview;
MenuDrawFunction drawMatchEndLimitMenu;
MenuDrawFunction drawMusicVolumeBar;
MenuDrawFunction drawOpponentVehicleChoice;
MenuDrawFunction drawOverwriteBlockPreview;
MenuDrawFunction drawPasswordButtons;
MenuDrawFunction drawPlayerCountMenu;
MenuDrawFunction drawPlayerVehicleChoice;
MenuDrawFunction drawPoolLivesChoice;
MenuDrawFunction drawSkipFramesChoice;
MenuDrawFunction drawSoundVolumeBar;
MenuDrawFunction drawUnformattedCardWarning;
MenuDrawFunction drawVibrationChoice;
MenuDrawFunction linkMenuLines;

void drawMenuOptions(u8 *buffer, s32 y, MenuDrawFunction *callback, s32 count,
                     const char *const *labels, s32 selection, s32 flags, s32 style);

s32 moveMenuGridSelection(s32 slot, s32 selection, s32 count, s32 stride);

#endif
