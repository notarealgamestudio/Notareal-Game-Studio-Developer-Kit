// Legend Of Stevie - story data (editable tables).
// The story is a four-act Zelda-style arc: call to adventure, rising trials, a midpoint twist that wakes the
// main villain, a final boss, and a peaceful epilogue. All text is here so the story can be edited without
// touching the engine.
#ifndef STORY_DATA_H
#define STORY_DATA_H

#define STORY_ACT_N 4
static const char *const STORY_ACT[STORY_ACT_N] =
{
    "ACT 1: THE CALL",
    "ACT 2: THE HOLLOW RISES",
    "ACT 3: THE HOLLOW KING",
    "ACT 4: PEACE",
};

#define STORY_INTRO_N 3
static const char *const STORY_INTRO[STORY_INTRO_N] =
{
    "THE PLATEAU ONCE SANG WITH LIGHT.",
    "THE HOLLOW KING DRAINS IT DRY.",
    "ASH - FIND OLD MAN STEVE.",
};

#define STORY_ENDING_N 5
static const char *const STORY_ENDING[STORY_ENDING_N] =
{
    "THE HOLLOW KING FALLS.",
    "THE BLIGHT LIFTS FROM THE PLATEAU.",
    "THE GUARDIANS REST. THE SHRINES SING.",
    "STEVE: YOU WERE ALWAYS ENOUGH.",
    "THE PLATEAU IS AT PEACE.",
};

#define HOLLOW_NAME "THE HOLLOW KING"
#define HOLLOW_X 0.0f
#define HOLLOW_Z (-60.0f)
#define HOLLOW_HP_DEF 300.0f
#define HOLLOW_DMG_DEF 20.0f

#endif
