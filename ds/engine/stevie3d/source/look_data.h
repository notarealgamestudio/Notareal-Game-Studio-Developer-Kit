// Legend Of Stevie - BoTW 02 look presets (editable data table).
// Four times of day x five weathers drive sky, horizon, sun/moon, cloud, fog colour, ambient light,
// fog strength, cloud cover and rainfall. Colours are 5-bit RGB15 (use | BIT(15) for glColor).
// times: 0 dawn, 1 day, 2 sunset, 3 night. weathers: 0 clear, 1 cloudy, 2 rain, 3 storm, 4 haze.
#ifndef LOOK_DATA_H
#define LOOK_DATA_H

typedef struct
{
    u16 sky, horizon, sun, cloud, tint;
    u8 fogAmt;       // 0..32 distance haze strength
    u8 cloudAmt;     // 0..31 cloud cover
    u8 rain;         // 0 none, 1 rain, 2 storm
    u8 flash;        // 1 = lightning flashes in storms
} LookPreset;

static const char *const LOOK_TIME_NAME[4] = { "DAWN", "DAY", "SUNSET", "NIGHT" };
static const char *const LOOK_WX_NAME[5] = { "CLEAR", "CLOUDY", "RAIN", "STORM", "HAZE" };

static const LookPreset LOOK[4][5] =
{
    // DAWN
    {
        { RGB15(11, 13, 27), RGB15(30, 19, 17), RGB15(31, 24, 14), RGB15(26, 20, 24), RGB15(30, 27, 26),  8,  8, 0, 0 },
        { RGB15(14, 14, 24), RGB15(28, 21, 22), RGB15(26, 22, 18), RGB15(25, 22, 26), RGB15(28, 27, 27), 14, 20, 0, 0 },
        { RGB15( 8, 10, 17), RGB15(19, 15, 18), RGB15(16, 15, 17), RGB15(19, 17, 22), RGB15(23, 25, 29), 22, 28, 1, 0 },
        { RGB15( 5,  7, 12), RGB15(13, 11, 15), RGB15(10, 10, 13), RGB15(14, 13, 19), RGB15(19, 21, 27), 28, 31, 2, 1 },
        { RGB15(17, 18, 24), RGB15(30, 23, 20), RGB15(31, 26, 16), RGB15(27, 22, 21), RGB15(29, 28, 25), 24,  8, 0, 0 },
    },
    // DAY
    {
        { RGB15(14, 22, 31), RGB15(22, 29, 31), RGB15(31, 30, 26), RGB15(29, 30, 30), RGB15(31, 31, 31),  6,  8, 0, 0 },
        { RGB15(15, 18, 24), RGB15(22, 24, 26), RGB15(24, 24, 23), RGB15(24, 25, 26), RGB15(28, 29, 30), 14, 22, 0, 0 },
        { RGB15( 9, 12, 16), RGB15(15, 19, 22), RGB15(15, 17, 19), RGB15(18, 20, 23), RGB15(23, 26, 29), 22, 28, 1, 0 },
        { RGB15( 5,  7, 11), RGB15(10, 12, 16), RGB15( 9, 11, 14), RGB15(13, 14, 18), RGB15(20, 22, 27), 28, 31, 2, 1 },
        { RGB15(19, 23, 27), RGB15(29, 28, 24), RGB15(31, 28, 20), RGB15(27, 26, 24), RGB15(30, 29, 26), 26,  6, 0, 0 },
    },
    // SUNSET
    {
        { RGB15(15,  9, 24), RGB15(31, 17, 10), RGB15(31, 21,  8), RGB15(27, 16, 14), RGB15(30, 24, 22),  8,  8, 0, 0 },
        { RGB15(16, 11, 22), RGB15(29, 18, 15), RGB15(26, 19, 13), RGB15(24, 17, 19), RGB15(28, 24, 23), 15, 22, 0, 0 },
        { RGB15( 9,  7, 14), RGB15(18, 12, 13), RGB15(15, 12, 12), RGB15(17, 13, 18), RGB15(23, 22, 26), 22, 28, 1, 0 },
        { RGB15( 6,  5, 11), RGB15(13,  9, 12), RGB15(10,  8, 10), RGB15(13, 10, 16), RGB15(19, 19, 25), 28, 31, 2, 1 },
        { RGB15(20, 14, 22), RGB15(31, 22, 14), RGB15(31, 24, 12), RGB15(27, 19, 17), RGB15(29, 26, 24), 25,  6, 0, 0 },
    },
    // NIGHT
    {
        { RGB15( 4,  7, 16), RGB15( 8, 14, 25), RGB15(20, 26, 31), RGB15(12, 16, 25), RGB15(21, 23, 31),  8,  6, 0, 0 },
        { RGB15( 5,  8, 14), RGB15(10, 14, 21), RGB15(17, 20, 24), RGB15(13, 16, 21), RGB15(21, 23, 28), 15, 20, 0, 0 },
        { RGB15( 3,  5, 10), RGB15( 7, 10, 16), RGB15(12, 14, 18), RGB15(10, 12, 18), RGB15(18, 21, 27), 22, 28, 1, 0 },
        { RGB15( 2,  3,  7), RGB15( 5,  7, 11), RGB15( 8,  9, 12), RGB15( 8,  9, 14), RGB15(16, 18, 24), 28, 31, 2, 1 },
        { RGB15( 8, 10, 18), RGB15(16, 17, 22), RGB15(22, 24, 26), RGB15(15, 16, 22), RGB15(23, 24, 27), 26,  5, 0, 0 },
    },
};

#endif
