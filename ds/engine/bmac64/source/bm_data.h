/* BMAC GOES TO WAR - every tunable of the game lives in this one file, as plain tables.
 * Change a number, rebuild, and the game changes: no logic code needs touching.
 *   WEAPONS  - the nine guns (damage, fire rate, magazine, spread, pellets, reach, auto)
 *   MELEE    - Bmac's hand-to-hand list (fists are his only weapon until he finds a gun)
 *   ETYPES   - the enemy kinds (health, speed, gun, accuracy, size, colours)
 *   MISSIONS - four missions: map size, enemy mix, goal, which guns lie near the start, area names, theme
 *   THEMES   - sky, fog, floor, wall and prop colours of each mission
 *   CAST     - Bmac, Sgt. Ruiz, Doyle and Colonel Kane (colours)
 *   STORY    - every line of text the player reads: prologue, briefings, radio calls, debriefs, ending
 * Colours are RGB 0..31 (15-bit). World units: one map cell = CELL units, a person is about 1.8 tall. */
#ifndef BM_DATA_H
#define BM_DATA_H

/* ---- world / player tuning (60 logic ticks per second) ---- */
#define CELL 3.0f            /* world units per map cell */
#define WALL_H 3.6f          /* wall height */
#define CRATE_H 1.25f        /* crate height (blocks walking, not bullets) */
#define BAG_H 0.8f           /* sandbag height */
#define P_RADIUS 0.42f       /* body radius used for walking into walls */
#define P_SPEED 0.062f       /* walking speed, units per tick */
#define P_BACK 0.65f         /* backwards speed scale */
#define P_TURN 0.046f        /* turn rate, radians per tick at full stick */
#define P_HP 100
#define P_SHIELD 60
#define SHIELD_DELAY 150     /* ticks without damage before the shield refills */
#define SHIELD_RATE 0.35f    /* shield points back per tick while refilling */
#define SPRINT_TICKS 150
#define SPRINT_COOL 210
#define SPRINT_MUL 1.7f
#define START_GRENADES 3
#define GRENADE_DMG 14.0f
#define GRENADE_RADIUS 4.2f
#define AUTOAIM 0.16f        /* radians either side of the facing the shots may bend to reach an enemy */
#define SQUAD_REVIVE 70      /* ticks Bmac stands next to a downed squad mate to bring them back */
#define CAM_DIST 5.2f        /* third-person camera: distance behind, height, shoulder offset */
#define CAM_H 3.3f
#define CAM_SIDE 0.7f

/* ---- weapons: id, name, dmg per bullet, rate (ticks between shots), magazine, reserve, spread (rad), pellets, range, auto ---- */
enum { W_FISTS = 0, W_PISTOL, W_SMG, W_RIFLE, W_SHOTGUN, W_SNIPER, W_AK, W_DMR, W_LMG, W_MAGNUM, W_COUNT };
typedef struct { const char *name; float dmg; int rate, mag, reserve; float spread; int pellets; float range; int autofire; int reload; } WeaponDef;
static const WeaponDef WEAPONS[W_COUNT] = {
    { "FISTS",     0.0f,  0,   0,   0, 0.000f, 1,  0.0f, 0,  0 },
    { "M9 PISTOL", 2.0f, 16,  12,  60, 0.020f, 1, 30.0f, 0, 55 },
    { "MP5 SMG",   1.4f,  5,  30, 150, 0.060f, 1, 24.0f, 1, 70 },
    { "M4 RIFLE",  2.4f,  7,  30, 120, 0.030f, 1, 40.0f, 1, 75 },
    { "SHOTGUN",   1.6f, 34,   6,  36, 0.160f, 6, 14.0f, 0, 95 },
    { "SNIPER",    9.0f, 50,   5,  25, 0.004f, 1, 70.0f, 0, 90 },
    { "AK-47",     2.8f,  8,  30, 120, 0.045f, 1, 38.0f, 1, 80 },
    { "M14 DMR",   4.2f, 14,  20,  80, 0.012f, 1, 55.0f, 0, 70 },
    { "M60 LMG",   2.2f,  4, 100, 300, 0.070f, 1, 36.0f, 1, 130 },
    { "PYTHON",    5.5f, 28,   6,  42, 0.030f, 1, 32.0f, 0, 80 },
};

/* ---- melee (used with fists; the kick also works with a gun in hand) ----
 * dmg, reach, arc (radians either side of facing), frames the blow lasts, stun ticks, launch (knock into the air), lunge speed */
enum { M_JAB, M_CROSS, M_UPPER, M_KICK, M_SWEEP, M_THROW, M_KNEE, M_LOW, M_COUNT };
typedef struct { const char *name; float dmg, reach, arc; int frames, stun, launch; float lunge; } MeleeDef;
static const MeleeDef MELEE[M_COUNT] = {
    { "JAB",          2.6f, 2.2f, 0.55f,  9,  0,  0, 0.05f },
    { "CROSS",        3.4f, 2.2f, 0.50f, 12,  0,  0, 0.07f },
    { "UPPERCUT",     5.4f, 2.1f, 0.60f, 18, 45,  0, 0.04f },
    { "HOOK KICK",    4.2f, 2.7f, 0.50f, 16, 20,  0, 0.06f },
    { "LOW SWEEP",    3.4f, 2.7f, 0.70f, 18, 55,  0, 0.03f },
    { "THROW",        9.0f, 1.6f, 0.90f, 26, 70,  0, 0.00f },
    { "KNEE LAUNCH",  3.2f, 2.4f, 0.50f, 20,  0, 46, 0.05f },
    { "LOW KICK",     2.4f, 2.5f, 0.65f, 12,  0,  0, 0.04f },
};
#define COMBO_WINDOW 22      /* ticks after a blow in which the next Z press chains into the next hit */
#define COMBO_BONUS 0.25f    /* extra damage per hit already landed in the chain */

/* ---- enemies: name, hp, speed, shoot range, fire rate (ticks), bullet damage, bullets per shot, accuracy 0..1, height scale, colours ---- */
enum { E_GRUNT, E_HEAVY, E_SNIPER, E_KANE, E_TYPES };
typedef struct { const char *name; int hp; float speed, range; int rate, dmg, pellets; float acc, scale; int body[3], pants[3], head[3]; } EType;
static const EType ETYPES[E_TYPES] = {
    { "SOLDIER", 4,  0.040f, 16.0f, 30,  5, 1, 0.55f, 1.00f, { 12, 14, 8 },  { 9, 10, 6 },  { 22, 17, 13 } },
    { "HEAVY",   9,  0.026f, 11.0f, 52,  4, 3, 0.45f, 1.18f, { 8, 8, 10 },   { 6, 6, 8 },   { 20, 15, 11 } },
    { "SNIPER",  3,  0.020f, 34.0f, 105, 22, 1, 0.80f, 1.00f, { 6, 10, 6 },  { 5, 8, 5 },   { 22, 17, 13 } },
    { "COL. KANE", 44, 0.034f, 20.0f, 22, 7, 1, 0.60f, 1.12f, { 20, 4, 4 },  { 8, 3, 3 },   { 24, 19, 15 } },
};

/* ---- cast: body, trousers, skin, hair/cap colours ---- */
enum { C_BMAC, C_RUIZ, C_DOYLE, C_KANE, C_COUNT };
typedef struct { const char *name; int body[3], pants[3], skin[3], hair[3]; } CastDef;
static const CastDef CAST[C_COUNT] = {
    { "BMAC",      { 6, 22, 8 },   { 9, 11, 6 },  { 25, 19, 14 }, { 4, 3, 2 } },
    { "SGT. RUIZ", { 10, 14, 7 },  { 8, 10, 6 },  { 21, 15, 11 }, { 3, 3, 3 } },
    { "DOYLE",     { 12, 12, 16 }, { 8, 8, 12 },  { 27, 21, 17 }, { 22, 16, 6 } },
    { "COL. KANE", { 20, 4, 4 },   { 8, 3, 3 },   { 24, 19, 15 }, { 24, 24, 24 } },
};

/* ---- themes (one per mission) ---- */
typedef struct { const char *name; int sky0[3], sky1[3], fog[3], floorA[3], floorB[3], wall[3], wallLow[3], crate[3], bag[3], accent[3], sun[3]; int sunx, suny; float fogk; } ThemeDef;
static const ThemeDef THEMES[4] = {
    { "BEACH COMPOUND", { 4, 9, 22 },  { 30, 21, 11 }, { 24, 19, 13 }, { 24, 20, 12 }, { 22, 18, 11 }, { 21, 20, 17 }, { 14, 13, 11 }, { 14, 11, 6 },  { 20, 17, 10 }, { 30, 8, 4 },   { 31, 28, 16 }, 215, 92, 0.0115f },
    { "DARK HANGAR",    { 2, 3, 7 },   { 9, 10, 15 },  { 6, 7, 10 },   { 11, 11, 12 }, { 9, 9, 10 },   { 14, 15, 17 }, { 18, 16, 4 },  { 10, 12, 8 },  { 13, 12, 10 }, { 28, 24, 4 },  { 20, 22, 28 }, 70, 50, 0.0150f },
    { "BLACK FILE",     { 3, 5, 13 },  { 10, 12, 19 }, { 8, 10, 16 },  { 8, 10, 16 },  { 7, 9, 14 },   { 22, 21, 18 }, { 12, 12, 14 }, { 12, 9, 6 },   { 18, 16, 12 }, { 6, 14, 28 },  { 26, 28, 31 }, 240, 40, 0.0135f },
    { "LAST LIGHT",     { 9, 3, 7 },   { 31, 14, 8 },  { 20, 10, 8 },  { 11, 8, 5 },   { 10, 7, 4 },   { 14, 10, 7 },  { 9, 6, 4 },    { 12, 9, 5 },   { 19, 16, 10 }, { 31, 20, 4 },  { 31, 22, 10 }, 160, 112, 0.0130f },
};

/* ---- missions: layout style (0 scatter, 1 hangar ring, 2 office rooms, 3 trenches), size in cells, enemy counts, goal flags, guns near the start ---- */
typedef struct { const char *name, *brief; int layout, size, soldiers, heavies, snipers, boss, need_kill, need_intel, need_exit; int find[2]; const char *areas[4]; unsigned seed; } MissionDef;
static const MissionDef MISSIONS[4] = {
    { "INSERTION",   "CLEAR THE COMPOUND. EXTRACT.", 0, 32, 10, 0, 0, 0, 1, 0, 1, { W_PISTOL, W_RIFLE },   { "BEACH LANDING", "COMPOUND GATE", "COURTYARD", "EXTRACTION" }, 1111u },
    { "DARK HANGAR", "ELIMINATE THE GARRISON. NO SURVIVORS.",           1, 34, 11, 3, 0, 0, 1, 0, 0, { W_SMG, W_SHOTGUN },    { "TRUCK YARD", "HANGAR DOOR", "FLIGHT DECK", "REAR EXIT" },   2222u },
    { "BLACK FILE",  "RECOVER THE INTEL, THEN EXTRACT.",      2, 36, 11, 3, 2, 0, 0, 1, 1, { W_RIFLE, W_SMG },      { "PERIMETER FENCE", "OFFICE BLOCK", "RECORDS ROOM", "ROOFTOP" }, 3333u },
    { "LAST LIGHT",  "REACH THE COMMAND POST. KILL KANE.",      3, 38, 12, 4, 2, 1, 1, 0, 1, { W_SNIPER, W_SHOTGUN }, { "TRENCHES", "MOTOR POOL", "COMMAND POST", "HELIPAD" },    4444u },
};

/* ---- story text: max 38 characters per line ---- */
static const char *STORY_PROLOGUE[] = {
    "THE TRANSPORT WENT DOWN OFF THE COAST.",
    "BMAC WOKE UP ON THE SAND. NO GUN. NO",
    "RADIO. NO IDEA HOW HE GOT HERE.",
    "",
    "SGT. RUIZ AND DOYLE DRAGGED HIM OUT OF",
    "THE SURF. THE ISLAND BELONGS TO",
    "COLONEL KANE NOW, AND KANE SOLD THE",
    "UNIT'S CONVOY ROUTES TO THE HIGHEST",
    "BIDDER.",
    "",
    "BMAC IS NO SOLDIER. BUT HE HAS FISTS,",
    "A BIG MOUTH, AND NOWHERE ELSE TO GO.",
    0 };
static const char *STORY_BRIEF[4][5] = {
    { "RUIZ: STAY LOW. THE COMPOUND IS BEHIND", "THE DUNES. TAKE A GUARD'S GUN IF YOU", "CAN'T FIND ONE.", "DOYLE: OR JUST HIT THEM. YOU'RE", "GOOD AT THAT." },
    { "DOYLE: RADIO CHATTER SAYS KANE KEEPS", "HIS TROOPS IN A HANGAR NORTH OF HERE.", "RUIZ: WE TAKE IT BACK. EVERY LAST ONE.", "NO PRISONERS, NO ALARMS.", "" },
    { "RUIZ: THE HANGAR HAD A MAP. KANE'S", "BLACK FILE IS IN AN OFFICE BLOCK.", "DOYLE: BRIEFCASE, FIRST FLOOR,", "GUARDS ON EVERY DOOR.", "RUIZ: GRAB IT AND GET TO THE ROOF." },
    { "RUIZ: THE FILE NAMES KANE'S BUYERS.", "THIS IS IT. HE'S AT THE COMMAND POST.", "DOYLE: THERE'S A HELIPAD BEHIND IT.", "RUIZ: KANE DOESN'T LEAVE THIS ISLAND.", "BMAC: THAT'S MY LINE." },
};
static const char *STORY_CLEAR[4][4] = {
    { "COMPOUND CLEARED.", "DOYLE: NOT BAD FOR A GUY WHO", "STARTED WITH HIS FISTS.", "" },
    { "HANGAR SECURED.", "RUIZ: KANE'S BUYERS ARE ON A MAP", "IN THAT OFFICE BLOCK. WE MOVE NOW.", "" },
    { "BRIEFCASE RECOVERED.", "RUIZ: THE FILE HAS EVERY NAME. KANE'S", "BEEN SELLING OUR OWN CONVOYS.", "DOYLE: LET'S GO END HIM." },
    { "COLONEL KANE IS DOWN.", "", "", "" },
};
static const char *STORY_ENDING[] = {
    "KANE LAY IN THE DIRT OF HIS HELIPAD,",
    "THE BLACK FILE BURNING IN BMAC'S FIST.",
    "",
    "RUIZ CALLED IT IN. CONVOYS ARE SAFE.",
    "DOYLE SAID BMAC SHOULD ENLIST.",
    "",
    "BMAC SAID HE WANTED A SANDWICH.",
    "",
    "THE END",
    0 };
/* radio calls during a mission: first-kill, intel found, boss warning, low health, squad down, squad back */
static const char *RADIO[] = {
    "DOYLE: NICE SWING, BMAC!",
    "RUIZ: GOT THE BRIEFCASE! EXTRACT NOW!",
    "RUIZ: THAT'S KANE! HE'S THE TARGET!",
    "RUIZ: BMAC, YOU'RE HURT! GET TO COVER!",
    "BMAC: RUIZ IS DOWN! REVIVE HIM!",
    "DOYLE: THANKS, BIG GUY.",
    "COVER ME, I'M RELOADING!",
    "ALL HOSTILES DOWN. GO TO EXTRACTION.",
    "BMAC: FOUND A GUN. NOW WE'RE TALKING.",
    "KANE: FAR FROM HOME, AREN'T YOU BOY?",
};
#endif
