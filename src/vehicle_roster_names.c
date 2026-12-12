/*
 * Vehicle roster display name table (`vehicleRosterNames` / `D_8007FE54`
 * at 0x8007FE54..0x8007FE94, 64 B = 16 entries x 4 B `const char *`).
 *
 * Consumer & bounds evidence:
 *   - Indexed by vehicle variant 0..15 across drawCharacterPreview (src/player_menu.c),
 *     battle_messages.c, vehicle_hud_text.c, bullet_init.c, vehicle_drill.c,
 *     lunge_hit.c, and vehicle_pair_collision.c.
 *   - Matches the 16-entry ordering of vehicleSpecialHandlers (0x8007E4D8) and the
 *     companion special-weapon tables (vehicleSpecialStartingAmmo, etc.).
 *   - Retail alias D_8007FE54 is preserved in tools/ld_placements.txt.
 */
#include "common.h"

extern char nameAuger[]; /* "AUGER" */
extern char nameAxel[]; /* "AXEL" */
extern const char menuClubKidText[]; /* "CLUB KID" */
extern const char menuFirestarterText[]; /* "FIRESTARTER" */
extern const char menuFlowerPowerText[]; /* "FLOWER POWER" */
extern const char menuMrGrimmText[]; /* "MR. GRIMM" */
extern const char menuHammerheadText[]; /* "HAMMERHEAD" */
extern char nameMinion[]; /* "MINION" */
extern char nameOutlaw[]; /* "OUTLAW" */
extern const char menuRoadkillText[]; /* "ROADKILL" */
extern char nameSpectre[]; /* "SPECTRE" */
extern const char menuSweetToothText[]; /* "SWEET TOOTH" */
extern char nameThumper[]; /* "THUMPER" */
extern char nameWarthog[]; /* "WARTHOG" */
extern const char menuDarksideText[]; /* "DARKSIDE" */
extern const char menuPrimevalText[]; /* "PRIMEVAL" */

const char *vehicleRosterNames[16] = {
    nameAuger, /*  0: AUGER */
    nameAxel, /*  1: AXEL */
    menuClubKidText, /*  2: CLUB KID */
    menuFirestarterText, /*  3: FIRESTARTER */
    menuFlowerPowerText, /*  4: FLOWER POWER */
    menuMrGrimmText, /*  5: MR. GRIMM */
    menuHammerheadText, /*  6: HAMMERHEAD */
    nameMinion, /*  7: MINION */
    nameOutlaw, /*  8: OUTLAW */
    menuRoadkillText, /*  9: ROADKILL */
    nameSpectre, /* 10: SPECTRE */
    menuSweetToothText, /* 11: SWEET TOOTH */
    nameThumper, /* 12: THUMPER */
    nameWarthog, /* 13: WARTHOG */
    menuDarksideText, /* 14: DARKSIDE */
    menuPrimevalText, /* 15: PRIMEVAL */
};
