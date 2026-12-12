#ifndef TM3_FRONT_END_MENUS_H
#define TM3_FRONT_END_MENUS_H

#include "player_menu.h"

typedef struct {
    s16 x0, y0;
    u8 r0, g0, b0, pad0;
    s16 x1, y1;
    u8 r1, g1, b1, pad1;
} MenuLineSpec;

extern MenuLineSpec menuFrameLines[4];
extern Menu *playerVehicleMenus[4], *opponentMenus[7];

typedef struct {
    Menu header;
    MenuEntry entries[1];
} MenuWith1Entry;

typedef struct {
    Menu header;
    MenuEntry entries[2];
} MenuWith2Entries;

typedef struct {
    Menu header;
    MenuEntry entries[3];
} MenuWith3Entries;

typedef struct {
    Menu header;
    MenuEntry entries[4];
} MenuWith4Entries;

typedef struct {
    Menu header;
    MenuEntry entries[7];
} MenuWith7Entries;

extern MenuWith4Entries mainMenu;
extern MenuWith1Entry waitingForConsoleMenu;
extern MenuWith2Entries waitingForLinkMenu;
extern MenuWith2Entries linkedGameMenu;
extern MenuWith3Entries newGameMenu;
extern MenuWith2Entries tournamentMenu;
extern MenuWith2Entries allyMenu;
extern MenuWith3Entries deathmatchMenu;
extern MenuWith4Entries customDeathmatchMenu;
extern MenuWith2Entries opponent1Menu;
extern MenuWith2Entries opponent2Menu;
extern MenuWith2Entries opponent3Menu;
extern MenuWith2Entries opponent4Menu;
extern MenuWith2Entries opponent5Menu;
extern MenuWith2Entries opponent6Menu;
extern MenuWith2Entries opponent7Menu;
extern MenuWith3Entries player1Menu;
extern MenuWith3Entries player2Menu;
extern MenuWith3Entries player3Menu;
extern MenuWith3Entries player4Menu;
extern MenuWith1Entry characterImageMenu;
extern MenuWith4Entries playerSettingsMenu;
extern MenuWith1Entry buttonSettingsMenu;
extern MenuWith2Entries loadGameMenu;
extern MenuWith1Entry loadCardSlotMenu;
extern MenuWith1Entry passwordMenu;
extern MenuWith7Entries settingsMenu;
extern MenuWith1Entry adjustScreenMenu;
extern MenuWith1Entry creditsMenu;
extern MenuWith2Entries saveSettingsPromptMenu;
extern MenuWith1Entry chooseCardBlockMenu;
extern MenuWith2Entries overwriteSettingsMenu;
extern MenuWith1Entry savingSettingsMenu;
extern MenuWith1Entry savedSettingsMenu;
extern MenuWith1Entry saveErrorMenu;
extern MenuWith2Entries formatCardPromptMenu;
extern MenuWith1Entry formattingCardMenu;
extern MenuWith1Entry formattedCardMenu;
extern MenuWith1Entry formatErrorMenu;

#endif
