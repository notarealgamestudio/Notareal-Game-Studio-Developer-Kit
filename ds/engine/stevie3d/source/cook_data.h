// Legend Of Stevie - BoTW 02 cooking data (editable tables).
// Six wild ingredient nodes placed in the world and six two-ingredient recipes. Each recipe heals HP,
// restores stamina, gives bonus max HP (hearts) or grants cold guard seconds. Colours are 5-bit RGB15.
// Ingredient state: 0 ready in the world, 1 picked (in the bag), 2 used and regrowing at the campfire.
#ifndef COOK_DATA_H
#define COOK_DATA_H

#define ING_N 6
typedef struct { const char *name; u16 col; float x, z; } IngDef;
static const IngDef ING_DEF[ING_N] =
{
    { "MEADOW HERB",  RGB15(10, 27, 12) | BIT(15),  -6.0f,  27.0f },
    { "SUN PEPPER",   RGB15(30, 14,  5) | BIT(15),  14.0f,   8.0f },
    { "STOUT SHROOM", RGB15(22, 17, 12) | BIT(15), -16.0f,  38.0f },
    { "STORM BERRY",  RGB15(18, 14, 30) | BIT(15),  22.0f,  22.0f },
    { "FROST MINT",   RGB15(14, 26, 30) | BIT(15), -28.0f,   4.0f },
    { "HEART BEET",   RGB15(30,  6, 10) | BIT(15),  30.0f, -36.0f },
};

#define REC_N 6
typedef struct
{
    const char *name;
    u8 a, b;         // the two ingredient indices (a != b)
    u8 heal;         // HP restored
    u8 stam;         // stamina restored
    u8 hearts;       // bonus hearts (each +10 max HP)
    u8 cold;         // cold guard seconds
    u16 col;         // dish colour for future picker art
} RecipeDef;
static const RecipeDef REC_DEF[REC_N] =
{
    { "HEARTY STEW",  0, 5, 70, 10, 1,  0, RGB15(31, 12, 10) | BIT(15) },
    { "SPICY SKEWER", 1, 2, 35, 30, 0, 90, RGB15(31, 18,  6) | BIT(15) },
    { "STORM TONIC",  3, 4, 20, 80, 0,  0, RGB15(18, 16, 31) | BIT(15) },
    { "FROST ELIXIR", 4, 1, 25, 40, 0, 60, RGB15(14, 26, 31) | BIT(15) },
    { "EMBER BROTH",  1, 0, 45, 10, 0, 45, RGB15(31, 22, 10) | BIT(15) },
    { "TRAIL MIX",    0, 3, 40, 25, 0,  0, RGB15(24, 20, 10) | BIT(15) },
};

#endif
