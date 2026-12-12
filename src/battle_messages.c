#include "font_data.h"
#include "campaign_level.h"
#include "psyq_memory.h"
#include "battle_state.h"
#include "controller_lookup.h"
#include "text_render.h"
#include "input_slot.h"

extern const char prepareToText[], battleOpponentFormat[], playSinglePlayerText[], onHarderDifficultyText[];
extern const char endingMoviesText[], playHarderDifficultyText[], prepareForText[], finalBattleText[];
extern const char regenerationText[], activatedText[];
extern const char *vehicleRosterNames[];

extern const char victoryText[sizeof("YOU WON TWISTED METAL!")] __attribute__((aligned(4)));
extern s32 formatGameText(char *dst, const char *format, ...);
extern void generateCampaignPassword(s32 difficulty, s32 level, s32 character, u16 *buttons);

void drawBattleMessages(u8 *frame) {
    BattleState *state = &gBattleState;
    char message[64];
    if (state->upcomingBattle) {
        const char *lines[] = {prepareToText, message};
        formatGameText(message, battleOpponentFormat, vehicleRosterNames[state->characters[state->rosterCount]]);
        drawBattleCenteredText((TextFrame *)frame, &largeTextFont.font, lines, 2);
    } else if (state->won) {
        s32 players;
        __builtin_memcpy(message, victoryText, sizeof(victoryText));
        players = state->playerCount + state->additionalPlayers;
        if (players == 1 && state->difficulty) {
            const char *lines[] = {message};
            drawBattleCenteredText((TextFrame *)frame, &largeTextFont.font, lines, 1);
            return;
        }
        if (players != 1 && !state->difficulty) {
            const char *lines[] = {message, playSinglePlayerText, onHarderDifficultyText, endingMoviesText};
            drawBattleCenteredText((TextFrame *)frame, &largeTextFont.font, lines, 4);
            return;
        }
        if (players != 1 && state->difficulty) {
            const char *lines[] = {message, playSinglePlayerText, endingMoviesText};
            drawBattleCenteredText((TextFrame *)frame, &largeTextFont.font, lines, 3);
            return;
        }
        {
            const char *lines[] = {message, playHarderDifficultyText, endingMoviesText};
            drawBattleCenteredText((TextFrame *)frame, &largeTextFont.font, lines, 3);
            return;
        }
    } else if (state->nextLevel) {
        const char *lines[2];
        s32 level;
        memset(lines, 0, sizeof(lines));
        lines[0] = prepareForText;
        level = state->level + 1;
        lines[1] = level == 7 ? finalBattleText : campaignLevelNames[level];
        drawBattleCenteredText((TextFrame *)frame, &largeTextFont.font, lines, 2);
        if (gBattleState.playerCount + gBattleState.additionalPlayers < 2) {
            u16 buttons[16];
            char labels[16];
            s32 i;
            generateCampaignPassword(gBattleState.difficulty, gBattleState.level + 1, gBattleState.characters[0],
                          buttons);
            labels[0] = 0;
            for (i = 0; buttons[i]; i++) {
                const char *label = getControllerButtonLabel(buttons[i], controllerInputSlots[0].bindingProfile);
                if (label) {
                    PsyqStrcat((s8 *)labels, (const s8 *)label);
                }
            }
            drawGameText(labels, &controllerIconFont, 160, 180, (TextFrame *)frame, ((TextFrame *)frame)->orderingTable, 4);
        }
    } else if (state->regeneration) {
        const char *lines[2];
        lines[0] = regenerationText;
        lines[1] = activatedText;
        drawBattleCenteredText((TextFrame *)frame, &largeTextFont.font, lines, 2);
    }
}
