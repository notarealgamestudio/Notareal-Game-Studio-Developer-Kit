// Legend Of Stevie - BoTW 02 pixel face art (editable table, WP-7.135).
// Three 16x16 pixel faces drawn on the bottom screen: Ash, Stevie and Old Man Steve.
// Edit a row string or a palette colour to change the art; draw_face() in main.c draws each run of
// same-colour pixels as one solid rect, so the cost stays low.
// Row characters: '.' = clear, '0'..'7' = index into that face's palette.
#ifndef FACE_DATA_H
#define FACE_DATA_H

#define FACE_N 3
#define FACE_W 16
#define FACE_H 16

#define FACE_ASH    0
#define FACE_STEVIE 1
#define FACE_STEVE  2

typedef struct
{
    const char *name;
    const char *rows[FACE_H];
    u16 pal[8];
} FaceDef;

static const FaceDef FACE_DEF[FACE_N] =
{
    // ASH: brown hair, tan skin, blue eyes, green tunic collar.
    {
        "ASH",
        {
            "................",
            ".....000000.....",
            "....01111110....",
            "...0111111110...",
            "...0112222110...",
            "...0133333310...",
            "..013333333310..",
            "..033333333330..",
            "..035633365330..",
            "..035533335530..",
            "..033333333330..",
            "..033334433330..",
            "...0333333330...",
            "....03333330....",
            "...0777777770...",
            "..077777777770..",
        },
        {
            RGB15( 3,  2,  2) | BIT(15),   // 0 outline
            RGB15(18, 10,  4) | BIT(15),   // 1 hair
            RGB15(11,  6,  2) | BIT(15),   // 2 hair shade
            RGB15(28, 20, 14) | BIT(15),   // 3 skin
            RGB15(20, 12,  8) | BIT(15),   // 4 skin shade / mouth
            RGB15( 4, 16, 26) | BIT(15),   // 5 eye
            RGB15(30, 30, 30) | BIT(15),   // 6 white
            RGB15( 8, 22, 10) | BIT(15),   // 7 tunic
        },
    },
    // STEVIE: auburn hair, fair skin, green eyes, gold collar.
    {
        "STEVIE",
        {
            "................",
            "....00000000....",
            "...0111111110...",
            "..011111111110..",
            "..011222221110..",
            "..012333333210..",
            "..033333333330..",
            "..036533335630..",
            "..036533335630..",
            "..033333333330..",
            "..033334433330..",
            "..033333333330..",
            "...0333333330...",
            "....03333330....",
            "...0777777770...",
            "..077777777770..",
        },
        {
            RGB15( 3,  2,  2) | BIT(15),   // 0 outline
            RGB15(26, 10,  4) | BIT(15),   // 1 hair
            RGB15(17,  6,  2) | BIT(15),   // 2 hair shade
            RGB15(30, 23, 18) | BIT(15),   // 3 skin
            RGB15(22, 14, 10) | BIT(15),   // 4 skin shade / mouth
            RGB15( 6, 24, 10) | BIT(15),   // 5 eye
            RGB15(30, 30, 30) | BIT(15),   // 6 white
            RGB15(26, 20,  6) | BIT(15),   // 7 gold collar
        },
    },
    // OLD MAN STEVE: white hair and beard, tan skin, dark eyes, blue robe.
    {
        "OLD MAN STEVE",
        {
            "................",
            "....00000000....",
            "...0666666660...",
            "..066666666660..",
            "..066666666660..",
            "..063333333360..",
            "..033333333330..",
            "..035333335330..",
            "..035333335330..",
            "..033333333330..",
            "..036666666630..",
            "..066666666660..",
            "..066666666660..",
            "...0666666660...",
            "...0777777770...",
            "..077777777770..",
        },
        {
            RGB15( 3,  3,  4) | BIT(15),   // 0 outline
            RGB15(28, 28, 28) | BIT(15),   // 1 hair
            RGB15(18, 18, 20) | BIT(15),   // 2 hair shade
            RGB15(26, 19, 13) | BIT(15),   // 3 skin
            RGB15(18, 12,  8) | BIT(15),   // 4 skin shade
            RGB15( 4,  4,  8) | BIT(15),   // 5 eye
            RGB15(30, 30, 30) | BIT(15),   // 6 white hair / beard
            RGB15( 8, 12, 24) | BIT(15),   // 7 robe
        },
    },
};

#endif
