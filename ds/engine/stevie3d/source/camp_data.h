// Legend Of Stevie - BoTW 02 enemy camp data (editable tables).
// Three camps on the plateau. Each camp has two guards from the existing enemy kinds (FOE_HUSK, FOE_BRUTE,
// FOE_ARCHER in main.c), a tent, a camp fire and a reward chest. Walking within CAMP_WAKE metres wakes both guards
// together. When both guards are down the camp is cleared and its chest can be opened with a sword swing for
// campReward max HP (default +20, tunable on the TUNE page). Cleared and opened flags save in slot byte 83.
#ifndef CAMP_DATA_H
#define CAMP_DATA_H

#define CAMP_N 3
#define CAMP_GUARDS 2
#define CAMP_WAKE 10.0f

typedef struct { const char *name; float x, z; u8 guard[CAMP_GUARDS]; } CampDef;

// Guard kinds use the main.c enum: 0 HUSK, 1 BRUTE, 2 ARCHER.
static const CampDef CAMP_DEF[CAMP_N] =
{
    { "SOUTH CAMP",  60.0f, -20.0f, { 0, 2 } },   // husk + archer
    { "WEST CAMP",  -70.0f, -10.0f, { 0, 1 } },   // husk + brute
    { "NORTH CAMP",  70.0f,  60.0f, { 2, 1 } },   // archer + brute
};

// Patrol posts for the two guards, as offsets from the camp centre.
static const float CAMP_POST[CAMP_GUARDS][3][2] =
{
    { { -3.0f,  2.0f }, { -1.0f,  4.0f }, { -4.0f, -1.0f } },
    { {  3.0f,  2.0f }, {  1.0f,  4.0f }, {  4.0f, -1.0f } },
};

// Prop offsets from the camp centre: tent, camp fire and reward chest.
#define CAMP_TENT_X  (-3.0f)
#define CAMP_TENT_Z  (-2.0f)
#define CAMP_FIRE_X   2.5f
#define CAMP_FIRE_Z  (-1.5f)
#define CAMP_CHEST_X  0.0f
#define CAMP_CHEST_Z  2.5f

#endif
