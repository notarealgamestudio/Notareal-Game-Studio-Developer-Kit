// Legend Of Stevie - story data (editable tables).
// The story is a four-act Zelda-style arc: call to adventure, rising trials, a midpoint twist that wakes the
// main villain, a final boss, and a peaceful epilogue. All text is here so the story can be edited without
// touching the engine.
// WP-7.147: the opening is a six-page illustrated cutscene shown after a new game starts, and the midpoint has its
// own two-page cutscene. A heading, a body sentence or two and an optional face portrait per page.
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

// Opening cutscene (new game). FACE values match face_data.h: 0 = Ash, 1 = Stevie, 2 = Old Man Steve, -1 = none.
#define STORY_INTRO_N 6
static const char *const STORY_INTRO_HEAD[STORY_INTRO_N] =
{
    "THE PLATEAU",
    "THE HOLLOW KING",
    "ASH AND STEVIE",
    "FIND OLD MAN STEVE",
    "YOUR QUEST",
    "CONTROLS",
};
static const char *const STORY_INTRO[STORY_INTRO_N] =
{
    "THE PLATEAU ONCE SANG WITH LIGHT. GREEN FIELDS FED FOUR SHRINES, AND A TALL TOWER KEPT WATCH OVER THE ROAD.",
    "NOW THE HOLLOW KING DRAINS IT DRY. HIS GUARDS WALK THE ROAD, AND THE SKY TURNS DARK.",
    "YOU ARE ASH. YOUR SISTER STEVIE WAITS UNTIL YOU HAVE DONE YOUR PART. OLD MAN STEVE WAITS BY THE FIRE JUST AHEAD.",
    "WALK UP TO OLD MAN STEVE AND PRESS A TO TALK. HE WILL GIVE YOU THE ANBERNIC SLATE. FOLLOW THE GOLD BEACON AND THE ARROW ON THE BOTTOM SCREEN.",
    "TAKE THE SLATE. OPEN THE CHEST. CLEAR A SHRINE. CLIMB THE TOWER. BEAT ONE OF EACH FOE. THEN RESTORE THE THREE GUARDIANS AND FACE THE HOLLOW KING IN THE NORTH RING.",
    "PAD WALK  X RUN  B JUMP  Y SHIELD OR GLIDER  A SWORD (HOLD FOR HEAVY)  START PAUSES  SELECT TURNS PAGES. TAP THE BOTTOM SCREEN FOR THE TABS.",
};
static const signed char STORY_INTRO_FACE[STORY_INTRO_N] = { -1, -1, 0, 2, -1, -1 };

// Midpoint cutscene: plays the first time Ash's four missions are done and the Hollow King wakes.
#define STORY_MID_N 2
static const char *const STORY_MID_HEAD[STORY_MID_N] =
{
    "THE HOLLOW KING WAKES",
    "THE GUARDIANS FELL",
};
static const char *const STORY_MID[STORY_MID_N] =
{
    "THE SKY DARKENS OVER THE PLATEAU. IN THE NORTH RING, THE HOLLOW KING OPENS HIS EYES.",
    "THREE GUARDIANS FELL TO THE DARK. RESTORE THEM IN THEIR DUNGEONS. THEN GO NORTH AND FACE THE HOLLOW KING.",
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
