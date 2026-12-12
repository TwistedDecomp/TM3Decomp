#include "player.h"

s32 movieExit = 0;
MovieStream movieStreams[MOVIE_COUNT] = {
    { 80, 1 }, /* 989STUDI.STR */
    { 1787, 1 }, /* INTRO.STR */
    { 570, 1 }, /* AUGER.STR */
    { 620, 1 }, /* AXEL.STR */
    { 616, 1 }, /* CLUBKID.STR */
    { 562, 1 }, /* FIRE.STR */
    { 571, 1 }, /* FPOWER.STR */
    { 306, 1 }, /* GRIMM.STR */
    { 614, 1 }, /* HAMMER.STR */
    { 599, 1 }, /* MINION.STR */
    { 536, 1 }, /* OUTLAW.STR */
    { 663, 1 }, /* RDKILL.STR */
    { 531, 1 }, /* SPECTRE.STR */
    { 547, 1 }, /* SWEET.STR */
    { 559, 1 }, /* THUMPER.STR */
    { 588, 1 }, /* WARTHOG.STR */
};
s32 frameWidth = 0;
s32 frameHeight = 0;
