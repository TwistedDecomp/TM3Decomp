#include "controller_lookup.h"

/* The menu font maps these single-character strings to controller glyphs. */
#define GLYPH_LABEL __attribute__((section(".sdata.glyphs"), aligned(4)))

const char controllerGlyphV[] GLYPH_LABEL = "v";
const char controllerGlyphU[] GLYPH_LABEL = "u";
const char controllerGlyphT[] GLYPH_LABEL = "t";
const char controllerGlyphS[] GLYPH_LABEL = "s";
const char controllerGlyphQ[] GLYPH_LABEL = "q";
const char controllerGlyphO[] GLYPH_LABEL = "o";
const char controllerGlyphN[] GLYPH_LABEL = "n";
const char controllerGlyphM[] GLYPH_LABEL = "m";
const char controllerGlyphL[] GLYPH_LABEL = "l";
const char controllerGlyphK[] GLYPH_LABEL = "k";
const char controllerGlyphI[] GLYPH_LABEL = "i";
const char controllerGlyphF[] GLYPH_LABEL = "f";
const char controllerGlyphD[] GLYPH_LABEL = "d";
const char controllerGlyphA[] GLYPH_LABEL = "a";
const char unboundButtonText[] GLYPH_LABEL = "?";

/* Four labels also serve the menu legends at their original addresses. */
extern char controllerGlyphC[], controllerGlyphH[], controllerGlyphP[], controllerGlyphR[];

ControllerEntry controllerButtonEntries[CONTROLLER_BUTTON_ENTRY_COUNT] = {
    { .mask = 0x0020, .label = controllerGlyphA, .glyphCode = 'a' },
    { .mask = 0x0010, .label = controllerGlyphC, .glyphCode = 'c' },
    { .mask = 0x0020, .label = controllerGlyphD, .glyphCode = 'd' },
    { .mask = 0x0010, .label = controllerGlyphF, .glyphCode = 'f' },
    { .mask = 0x0040, .label = controllerGlyphH, .glyphCode = 'h' },
    { .mask = 0x0080, .label = controllerGlyphI, .glyphCode = 'i' },
    { .mask = 0x8000, .label = controllerGlyphK, .glyphCode = 'k' },
    { .mask = 0x2000, .label = controllerGlyphL, .glyphCode = 'l' },
    { .mask = 0x1000, .label = controllerGlyphM, .glyphCode = 'm' },
    { .mask = 0x4000, .label = controllerGlyphN, .glyphCode = 'n' },
    { .mask = 0x0100, .label = controllerGlyphO, .glyphCode = 'o' },
    { .mask = 0x0800, .label = controllerGlyphP, .glyphCode = 'p' },
    { .mask = 0x0004, .label = controllerGlyphQ, .glyphCode = 'q' },
    { .mask = 0x0008, .label = controllerGlyphR, .glyphCode = 'r' },
    { .mask = 0x0001, .label = controllerGlyphS, .glyphCode = 's' },
    { .mask = 0x0002, .label = controllerGlyphT, .glyphCode = 't' },
    { .mask = 0x0200, .label = controllerGlyphU, .glyphCode = 'u' },
    { .mask = 0x0400, .label = controllerGlyphV, .glyphCode = 'v' },
};
