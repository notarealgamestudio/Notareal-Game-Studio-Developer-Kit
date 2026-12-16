// Legend Of Stevie - BoTW 02 shrine puzzle data (editable tables).
// Each shrine is a glyph lock: three glyph stones stand around the pad. Strike a glyph with the sword to light it;
// a glyph with req != ELEM_NONE needs the sword charged with that element (chem_data.h) or it refuses with a
// message. When enough glyphs are lit (SHRINE_NEED, default 3, tunable on the TUNE page) the pad awakens and
// stepping on it clears the shrine for a stamina vessel (shrineStamina, default +25, tunable).
#ifndef SHRINE_DATA_H
#define SHRINE_DATA_H

#define SHRINE_GLYPHS 3

typedef struct { float ox, oz; u8 req; } ShrineGlyphDef;   // offset from the shrine pad and required element (0 = any)
typedef struct { const char *tag; ShrineGlyphDef g[SHRINE_GLYPHS]; } ShrinePuzDef;

static const ShrinePuzDef SHRINE_PUZ[4] =
{
    // 1 PLATEAU (18,-8): tutorial glyphs, any sword hit works
    { "PLATEAU", { { -4.4f,  0.4f, 0 }, { 4.4f,  0.4f, 0 }, { 0.0f, -4.6f, 0 } } },
    // 2 GROVE (-34,28): the west glyph wants a FIRE sword
    { "GROVE",   { { -4.4f,  0.4f, 1 }, { 4.4f,  0.4f, 0 }, { 0.0f, -4.6f, 0 } } },
    // 3 RIDGE (30,42): FIRE (west) and ICE (east) glyphs
    { "RIDGE",   { { -4.4f,  0.4f, 1 }, { 4.4f,  0.4f, 3 }, { 0.0f, -4.6f, 0 } } },
    // 4 EAST (-54,-48): FIRE, WATER and ICE glyphs in turn
    { "EAST",    { { -4.4f,  0.4f, 1 }, { 4.4f,  0.4f, 2 }, { 0.0f, -4.6f, 3 } } },
};

#endif
