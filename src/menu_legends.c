#include "controller_legend.h"
#include "front_end_menus.h"

#define MENU_DATA __attribute__((section(".sdata.legends"), aligned(4)))

extern const char menuAcceptChangesText[];
extern const char menuAdvancesText[];
extern const char menuCancelChangesText[];
extern const char menuCenterScreenText[];
extern const char menuContinueText[];
extern const char menuDeathmatchText[];
extern const char menuEnterPasswordText[];
extern const char menuGameOverText[];
extern const char menuHitAButtonToAddText[];
extern const char menuToContinueText[];
extern const char menuTournamentText[];
extern char menuYesLabel[];
extern char menuNoLabel[];
extern char menuOnLabel[];
extern char menuOffLabel[];
extern char nameBlimp[];
extern char nameEgypt[];
extern char nameTokyo[];
extern char nameLondon[];
extern char nameWarthog[];
extern char nameThumper[];
extern char nameSpectre[];
extern char nameOutlaw[];
extern char nameMinion[];
extern char nameAxel[];
extern char nameAuger[];
extern char menuRepeatsLabel[];
extern char menuWonLabel[];
extern char menuPlayedLabel[];
extern char menuTurboLabel[];
extern char menuReverseLabel[];
extern char menuGasLabel[];
extern char menuBrakeLabel[];
extern char menuSelectLabel[];
extern char controllerGlyphH[];
extern char menuToQuitLabel[];
extern char controllerGlyphC[];
extern char menuBackLabel[];
extern char menuNextLabel[];
extern char menuChooseLabel[];
extern char controllerGlyphJE[];
extern char menuAdjustLabel[];
extern char controllerGlyphJ[];
extern char menuChangeLabel[];
extern char menuDoneLabel[];
extern char menuDefaultLabel[];
extern char controllerGlyphR[];
extern char menuClearLabel[];
extern char controllerGlyphP[];
extern char menuAddLabel[];
extern char menuCancelLabel[];
extern char menuAcceptLabel[];
extern char controllerGlyphEJ[];
extern char menuCreditsLabel[];
extern char menuBlankLabel[];
extern char menuPlayersLabel[];
extern char menuInfoLabel[];
extern char menuVehicleLabel[];
extern char menuAllyLabel[];
extern char menuCustomLabel[];
extern char menuWorldLabel[];

const char *menuNoYesChoices[2] MENU_DATA = { menuNoLabel, menuYesLabel };

char menuYesLabel[] MENU_DATA = "YES";

char menuNoLabel[] MENU_DATA = "NO";

const char *menuToggleChoices[2] MENU_DATA = { menuOffLabel, menuOnLabel };

char menuOnLabel[] MENU_DATA = "ON";

char menuOffLabel[] MENU_DATA = "OFF";

char nameBlimp[] MENU_DATA = "BLIMP";

char nameEgypt[] MENU_DATA = "EGYPT";

char nameTokyo[] MENU_DATA = "TOKYO";

char nameLondon[] MENU_DATA = "LONDON";

char nameWarthog[] MENU_DATA = "WARTHOG";

char nameThumper[] MENU_DATA = "THUMPER";

char nameSpectre[] MENU_DATA = "SPECTRE";

char nameOutlaw[] MENU_DATA = "OUTLAW";

char nameMinion[] MENU_DATA = "MINION";

char nameAxel[] MENU_DATA = "AXEL";

char nameAuger[] MENU_DATA = "AUGER";

const char *menuGameTypes[2] MENU_DATA = { menuTournamentText, menuDeathmatchText };

const char *chosenWorldChoices[2] MENU_DATA = { menuRepeatsLabel, menuAdvancesText };

char menuRepeatsLabel[] MENU_DATA = "REPEATS";

const char *matchCountChoices[2] MENU_DATA = { menuPlayedLabel, menuWonLabel };

char menuWonLabel[] MENU_DATA = "WON";

char menuPlayedLabel[] MENU_DATA = "PLAYED";

char menuTurboLabel[] MENU_DATA = "TURBO";

char menuReverseLabel[] MENU_DATA = "REVERSE";

char menuGasLabel[] MENU_DATA = "GAS";

char menuBrakeLabel[] MENU_DATA = "BRAKE";

struct { ControllerLegend header; LegendEntry entries[1]; } legendSelectData MENU_DATA = {
    { 1 },
    {
        { controllerGlyphH, menuSelectLabel },
    }
};

char menuSelectLabel[] MENU_DATA = "SELECT";

char controllerGlyphH[] MENU_DATA = "h";

struct { ControllerLegend header; LegendEntry entries[1]; } legendContinueData MENU_DATA = {
    { 1 },
    {
        { controllerGlyphH, menuToContinueText },
    }
};

struct { ControllerLegend header; LegendEntry entries[1]; } legendQuitData MENU_DATA = {
    { 1 },
    {
        { controllerGlyphC, menuToQuitLabel },
    }
};

char menuToQuitLabel[] MENU_DATA = "TO QUIT";

char controllerGlyphC[] MENU_DATA = "c";

struct { ControllerLegend header; LegendEntry entries[1]; } legendRoundContinueData MENU_DATA = {
    { 1 },
    {
        { controllerGlyphH, menuToContinueText },
    }
};

struct { ControllerLegend header; LegendEntry entries[2]; } legendGameOverData MENU_DATA = {
    { 2 },
    {
        { 0, menuGameOverText },
        { controllerGlyphH, menuToContinueText },
    }
};

struct { ControllerLegend header; LegendEntry entries[1]; } legendBackData MENU_DATA = {
    { 1 },
    {
        { controllerGlyphC, menuBackLabel },
    }
};

char menuBackLabel[] MENU_DATA = "BACK";

struct { ControllerLegend header; LegendEntry entries[2]; } legendSelectBackData MENU_DATA = {
    { 2 },
    {
        { controllerGlyphH, menuSelectLabel },
        { controllerGlyphC, menuBackLabel },
    }
};

struct { ControllerLegend header; LegendEntry entries[2]; } legendNextBackData MENU_DATA = {
    { 2 },
    {
        { controllerGlyphH, menuNextLabel },
        { controllerGlyphC, menuBackLabel },
    }
};

char menuNextLabel[] MENU_DATA = "NEXT";

struct { ControllerLegend header; LegendEntry entries[2]; } legendSelectCancelChangesData MENU_DATA = {
    { 2 },
    {
        { controllerGlyphH, menuSelectLabel },
        { controllerGlyphC, menuCancelChangesText },
    }
};

struct { ControllerLegend header; LegendEntry entries[2]; } legendAcceptCancelChangesData MENU_DATA = {
    { 2 },
    {
        { controllerGlyphH, menuAcceptChangesText },
        { controllerGlyphC, menuCancelChangesText },
    }
};

struct { ControllerLegend header; LegendEntry entries[3]; } legendChooseSlotData MENU_DATA = {
    { 3 },
    {
        { controllerGlyphJE, menuChooseLabel },
        { controllerGlyphH, menuSelectLabel },
        { controllerGlyphC, menuBackLabel },
    }
};

char menuChooseLabel[] MENU_DATA = "CHOOSE";

char controllerGlyphJE[] MENU_DATA = "je";

struct { ControllerLegend header; LegendEntry entries[2]; } legendContinueBackData MENU_DATA = {
    { 2 },
    {
        { controllerGlyphH, menuContinueText },
        { controllerGlyphC, menuBackLabel },
    }
};

struct { ControllerLegend header; LegendEntry entries[2]; } legendAdjustBackData MENU_DATA = {
    { 2 },
    {
        { controllerGlyphJ, menuAdjustLabel },
        { controllerGlyphC, menuBackLabel },
    }
};

char menuAdjustLabel[] MENU_DATA = "ADJUST";

char controllerGlyphJ[] MENU_DATA = "j";

struct { ControllerLegend header; LegendEntry entries[2]; } legendAdjustCancelChangesData MENU_DATA = {
    { 2 },
    {
        { controllerGlyphJ, menuAdjustLabel },
        { controllerGlyphC, menuCancelChangesText },
    }
};

struct { ControllerLegend header; LegendEntry entries[1]; } legendChangeData MENU_DATA = {
    { 1 },
    {
        { controllerGlyphJ, menuChangeLabel },
    }
};

char menuChangeLabel[] MENU_DATA = "CHANGE";

struct { ControllerLegend header; LegendEntry entries[2]; } legendChangeBackData MENU_DATA = {
    { 2 },
    {
        { controllerGlyphJ, menuChangeLabel },
        { controllerGlyphC, menuBackLabel },
    }
};

struct { ControllerLegend header; LegendEntry entries[3]; } legendChangeBackDoneData MENU_DATA = {
    { 3 },
    {
        { controllerGlyphJ, menuChangeLabel },
        { controllerGlyphC, menuBackLabel },
        { controllerGlyphH, menuDoneLabel },
    }
};

char menuDoneLabel[] MENU_DATA = "DONE";

struct { ControllerLegend header; LegendEntry entries[2]; } legendDoneBackData MENU_DATA = {
    { 2 },
    {
        { controllerGlyphH, menuDoneLabel },
        { controllerGlyphC, menuBackLabel },
    }
};

struct { ControllerLegend header; LegendEntry entries[2]; } legendChangeCancelChangesData MENU_DATA = {
    { 2 },
    {
        { controllerGlyphJ, menuChangeLabel },
        { controllerGlyphC, menuCancelChangesText },
    }
};

struct { ControllerLegend header; LegendEntry entries[4]; } legendEditBindingsData MENU_DATA = {
    { 4 },
    {
        { controllerGlyphH, menuAddLabel },
        { controllerGlyphP, menuClearLabel },
        { controllerGlyphR, menuDefaultLabel },
        { controllerGlyphC, menuBackLabel },
    }
};

char menuDefaultLabel[] MENU_DATA = "DEFAULT";

char controllerGlyphR[] MENU_DATA = "r";

char menuClearLabel[] MENU_DATA = "CLEAR";

char controllerGlyphP[] MENU_DATA = "p";

char menuAddLabel[] MENU_DATA = "ADD";

struct { ControllerLegend header; LegendEntry entries[1]; } legendHitButtonToAddData MENU_DATA = {
    { 1 },
    {
        { 0, menuHitAButtonToAddText },
    }
};

struct { ControllerLegend header; LegendEntry entries[2]; } legendAcceptCancelData MENU_DATA = {
    { 2 },
    {
        { controllerGlyphH, menuAcceptLabel },
        { controllerGlyphC, menuCancelLabel },
    }
};

char menuCancelLabel[] MENU_DATA = "CANCEL";

char menuAcceptLabel[] MENU_DATA = "ACCEPT";

struct { ControllerLegend header; LegendEntry entries[1]; } legendEnterPasswordData MENU_DATA = {
    { 1 },
    {
        { 0, menuEnterPasswordText },
    }
};

struct { ControllerLegend header; LegendEntry entries[2]; } legendCenterScreenBackData MENU_DATA = {
    { 2 },
    {
        { controllerGlyphEJ, menuCenterScreenText },
        { controllerGlyphC, menuBackLabel },
    }
};

char controllerGlyphEJ[] MENU_DATA = "ej";

char menuCreditsLabel[] MENU_DATA = "CREDITS";

char menuBlankLabel[] MENU_DATA = "";

char menuPlayersLabel[] MENU_DATA = "PLAYERS";

Menu *newGameModeMenus[2] MENU_DATA = { &tournamentMenu.header, &deathmatchMenu.header };

char menuInfoLabel[] MENU_DATA = "INFO";

char menuVehicleLabel[] MENU_DATA = "VEHICLE";

char menuAllyLabel[] MENU_DATA = "ALLY";

char menuCustomLabel[] MENU_DATA = "CUSTOM";

char menuWorldLabel[] MENU_DATA = "WORLD";
