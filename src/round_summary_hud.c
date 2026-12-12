#include "text_render.h"
#include "game_random.h"
#include "font_data.h"
#include "psyq_memory.h"
#include "controller_legend.h"
#include "battle_state.h"
#include "hud_frame.h"

/* Small data: shared text highlight brightness (defined in text_lines.c). */
s32 textBrightness;
extern const char wonMatchText[], lostMatchText[], playerNumberFormat[], matchCountPrefixFormat[];
extern char summaryCountFormat[];
extern const char singleMatchPrefix[] __attribute__((aligned(4)));
extern char summaryYouText[] __attribute__((aligned(4)));
extern char summaryYouAllText[] __attribute__((aligned(4)));
extern char summaryWonText[] __attribute__((aligned(4)));
extern char summaryLostText[] __attribute__((aligned(4)));
extern ControllerLegend legendRoundContinue, legendGameOver;

extern s32 formatGameText(char *buffer, const char *format, ...);
extern s32 rsin(s32 angle);

/*
 * Draw the post-round summary overlay: winner/loser banner, match count and
 * WON/LOST table header, per-player win/loss rows with pulsing highlight on
 * the final qualifying row, blinking confirm legend, and overlay frame packets.
 */
void drawRoundSummaryHud(HudFrame *frame) {
    char text[64];
    s32 highlighted;
    s32 flags, i, y;

    if (!gBattleState.roundFinished) {
        return;
    }
    {
        const char *win[4] = {text, wonMatchText};
        const char *loss[4] = {text, lostMatchText};
        const char **lines;
        GameFont *font;

        if (gBattleState.roundWinner != -1) {
            if (gBattleState.playerCount == 1) {
                __builtin_memcpy(text, summaryYouText, sizeof("YOU"));
            } else {
                formatGameText(text, playerNumberFormat, (u32)gBattleState.roundWinner + 1);
            }
            lines = win;
        } else {
            if (gBattleState.playerCount == 1) {
                __builtin_memcpy(text, summaryYouText, sizeof("YOU"));
            } else {
                __builtin_memcpy(text, summaryYouAllText, sizeof("YOU ALL"));
            }
            lines = loss;
        }
        y = 24;
        y = drawTextLines((TextFrame *)frame, &largeTextFont.font, lines, 2, 160, y, 4);
        y += largeTextFont.font.lineHeight >> 1;
        if (gBattleState.roundsCompleted == 1) {
            __builtin_memcpy(text, singleMatchPrefix, sizeof("1 MATCH -"));
        } else {
            formatGameText(text, matchCountPrefixFormat, gBattleState.roundsCompleted);
        }
        drawTextLines((TextFrame *)frame, &largeTextFont.font, win, 1, 16, y, 0);
        __builtin_memcpy(text, summaryWonText, sizeof("WON"));
        drawTextLines((TextFrame *)frame, &largeTextFont.font, win, 1, 200, y, 4);
        __builtin_memcpy(text, summaryLostText, sizeof("LOST"));
        y = drawTextLines((TextFrame *)frame, &largeTextFont.font, win, 1, 280, y, 4);

        font = &menuTextFont.font;
        if (gBattleState.pendingExitReason == ROUND_EXIT_CONTINUE || gBattleState.playerCount == 1) {
            highlighted = -1;
        } else {
            /* Retail compares every row to -1 without updating the threshold. */
            s32 highlightThreshold = -1;
            for (i = 0; i < gBattleState.playerCount; i++) {
                if (gBattleState.participants[i].roundWins > highlightThreshold) {
                    highlighted = i;
                }
            }
        }
        for (i = 0; i < gBattleState.playerCount; i++) {
            if (gBattleState.playerCount == 1) {
                __builtin_memcpy(text, summaryYouText, sizeof("YOU"));
            } else {
                formatGameText(text, playerNumberFormat, i + 1);
            }
            if (i == highlighted) {
                flags = 2;
                textBrightness = 4096 + rsin((getBattleFrameNumber() & 0xFFF) << 8) / 2;
            } else {
                flags = 0;
            }
            drawTextLines((TextFrame *)frame, font, win, 1, 16, y, flags);
            formatGameText(text, summaryCountFormat, gBattleState.participants[i].roundWins);
            drawTextLines((TextFrame *)frame, font, win, 1, 200, y, flags | 4);
            formatGameText(text, summaryCountFormat, gBattleState.participants[i].roundLosses);
            y = drawTextLines((TextFrame *)frame, font, win, 1, 280, y, flags | 4);
        }
    }
    if (gBattleState.roundConfirmEnabled && !(((u32)getBattleFrameNumber() / 15) & 1)) {
        if (gBattleState.pendingExitReason == ROUND_EXIT_CONTINUE) {
            drawControllerLegend((RenderBuffer *)frame, &legendRoundContinue);
        } else {
            drawControllerLegend((RenderBuffer *)frame, &legendGameOver);
        }
    }
    gpuLinkPacket(&frame->orderingTable.tags[0], &frame->battlePackets[0].tag);
    gpuLinkPacket(&frame->orderingTable.tags[0], &frame->battlePackets[1].tag);
    gpuLinkPacket(&frame->orderingTable.tags[0], &frame->battlePackets[2].tag);
}
