// Legend Of Stevie - BoTW 02 elemental chemistry data (editable tables).
// Five elements: fire, water, ice, lightning, wind. Five charge stones stand in the world; walking over one
// charges the sword with that element. A sword hit puts the element on the foe; hitting a foe that already
// carries an element (or is wet from rain) looks up CHEM_REACT[carried][incoming] and fires the reaction.
// Colours are 5-bit RGB15 (use | BIT(15) for glColor).
#ifndef CHEM_DATA_H
#define CHEM_DATA_H

#define ELEM_NONE  0
#define ELEM_FIRE  1
#define ELEM_WATER 2
#define ELEM_ICE   3
#define ELEM_SHOCK 4
#define ELEM_WIND  5
#define CHEM_N     5

static const char *const CHEM_NAME[6] = { "NONE", "FIRE", "WATER", "ICE", "LIGHTNING", "WIND" };
static const char *const CHEM_SHORT[6] = { "-", "FIRE", "WATER", "ICE", "SHOCK", "WIND" };
static const u16 CHEM_COL[6] =
{
    0,
    RGB15(31, 10,  3) | BIT(15),   // fire
    RGB15( 8, 18, 31) | BIT(15),   // water
    RGB15(16, 29, 31) | BIT(15),   // ice
    RGB15(31, 27,  6) | BIT(15),   // lightning
    RGB15(14, 28, 18) | BIT(15),   // wind
};

// Status duration in seconds when an element lands with no reaction: burn, wet, freeze, shock, wind.
static const float CHEM_T[6] = { 0.0f, 4.0f, 6.0f, 3.0f, 3.0f, 3.0f };
static const float CHEM_BURN_DPS = 4.0f;     // fire status damage per second

// The five charge stones. Walking within 1.6 m charges the sword with that stone's element.
typedef struct { float x, z; u8 elem; } ChemNodeDef;
static const ChemNodeDef CHEM_NODE_DEF[CHEM_N] =
{
    { -24.0f,  6.0f, ELEM_FIRE },
    {  34.0f,  8.0f, ELEM_WATER },
    { -40.0f, 22.0f, ELEM_ICE },
    {  40.0f, 30.0f, ELEM_SHOCK },
    {   4.0f, 48.0f, ELEM_WIND },
};

// Reaction kinds
#define RX_NONE    0
#define RX_STEAM   1     // damage primary + half damage to other foes inside radius
#define RX_CHAIN   2     // damage primary + half damage to other foes inside radius
#define RX_SPREAD  3     // damage every foe inside radius and give it this element
#define RX_FREEZE  4     // damage primary and leave it frozen (elem/elemT)
#define RX_SHATTER 5     // extra damage to primary only
#define RX_MELT    6     // extra damage to primary and clear the old element
#define RX_BLOWOUT 7     // small damage, knock the primary back, clear the old element

typedef struct { const char *name; u8 kind; u8 dmg; u8 radius; u8 elem; u8 elemT; } ChemReact;

// CHEM_REACT[carried element][incoming element]. Column 0 (and row 0) has no reaction. An RX_NONE cell
// just replaces the carried element with the incoming one for CHEM_T[incoming] seconds.
static const ChemReact CHEM_REACT[6][6] =
{
    // carried NONE: any incoming element sticks
    { { "", RX_NONE, 0, 0, 0, 0 }, { "", RX_NONE, 0, 0, 0, 0 }, { "", RX_NONE, 0, 0, 0, 0 },
      { "", RX_NONE, 0, 0, 0, 0 }, { "", RX_NONE, 0, 0, 0, 0 }, { "", RX_NONE, 0, 0, 0, 0 } },
    // carried FIRE
    { { "", RX_NONE, 0, 0, 0, 0 },
      { "", RX_NONE, 0, 0, 0, 0 },
      { "STEAM BURST",   RX_STEAM,   18, 3, 0, 0 },
      { "THE ICE MELTS", RX_MELT,    12, 0, 0, 0 },
      { "FLAME SHOCK",   RX_SHATTER, 20, 0, ELEM_SHOCK, 3 },
      { "WILDFIRE",      RX_SPREAD,  22, 8, ELEM_FIRE, 5 } },
    // carried WATER (or wet from rain)
    { { "", RX_NONE, 0, 0, 0, 0 },
      { "STEAM BURST",   RX_STEAM,    18, 3, 0, 0 },
      { "", RX_NONE, 0, 0, 0, 0 },
      { "FROZEN SOLID",  RX_FREEZE,   16, 0, ELEM_ICE, 4 },
      { "CHAIN SHOCK",   RX_CHAIN,    30, 8, ELEM_SHOCK, 2 },
      { "BLOWN DRY",     RX_BLOWOUT,   8, 0, 0, 0 } },
    // carried ICE
    { { "", RX_NONE, 0, 0, 0, 0 },
      { "THE ICE MELTS", RX_MELT,     12, 0, 0, 0 },
      { "", RX_NONE, 0, 0, 0, 0 },
      { "", RX_NONE, 0, 0, 0, 0 },
      { "ICE SHATTERS",  RX_SHATTER,  28, 0, 0, 0 },
      { "FROST GALE",    RX_SPREAD,   14, 5, ELEM_ICE, 4 } },
    // carried LIGHTNING
    { { "", RX_NONE, 0, 0, 0, 0 },
      { "STATIC BURST",  RX_SHATTER,  18, 0, ELEM_FIRE, 3 },
      { "CHAIN SHOCK",   RX_CHAIN,    24, 8, ELEM_SHOCK, 2 },
      { "ICE SHATTERS",  RX_SHATTER,  22, 0, 0, 0 },
      { "", RX_NONE, 0, 0, 0, 0 },
      { "GALE SHOCK",    RX_SHATTER,  16, 0, ELEM_SHOCK, 3 } },
    // carried WIND
    { { "", RX_NONE, 0, 0, 0, 0 },
      { "WILDFIRE",      RX_SPREAD,   22, 8, ELEM_FIRE, 5 },
      { "BLOWN DRY",     RX_BLOWOUT,   8, 0, 0, 0 },
      { "FROST GALE",    RX_SPREAD,   14, 5, ELEM_ICE, 4 },
      { "", RX_NONE, 0, 0, 0, 0 },
      { "", RX_NONE, 0, 0, 0, 0 } },
};

#endif
