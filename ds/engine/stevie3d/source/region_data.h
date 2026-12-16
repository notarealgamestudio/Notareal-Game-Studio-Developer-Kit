// Legend Of Stevie - BoTW 02 region data (editable tables).
// The 384 x 384 m plateau is split into eight named regions: four 96 m columns across (x -192..192) and two
// 192 m rows (south z < 0, north z >= 0). Region index = (z < 0 ? 0 : 1) * 4 + column.
// Each region has one collectible token at (tx, tz). Collecting all eight unlocks the spin attack (hold A).
// Discovered regions save in slot byte 19 and collected tokens in slot byte 25.
#ifndef REGION_DATA_H
#define REGION_DATA_H

#define REGION_N 8

typedef struct { const char *name; float tx, tz; } RegionDef;

static const RegionDef REGION_DEF[REGION_N] =
{
    // north row (z 0..192)
    { "SUNKEN DESERT",  -150.0f,  60.0f },   // 0: x -192..-96, desert guardian dungeon
    { "WHISPER GROVE",   -60.0f,  70.0f },   // 1: x  -96..0,  grove shrine and campfire
    { "PLATEAU HEART",    40.0f,  80.0f },   // 2: x    0..96, spawn, ridge shrine, north camp
    { "GREENWILD GROVE", 150.0f,  60.0f },   // 3: x   96..192, forest guardian dungeon
    // south row (z -192..0)
    { "ASHEN WILDS",    -150.0f, -80.0f },   // 4: x -192..-96
    { "TOWER HILLS",     -60.0f, -80.0f },   // 5: x  -96..0,  tower, west camp, east shrine
    { "SOUTH FIELDS",     40.0f, -80.0f },   // 6: x    0..96,  plateau shrine, south camp
    { "STARFALL SPIRE",  150.0f, -80.0f },   // 7: x   96..192, storm guardian dungeon
};

#endif
