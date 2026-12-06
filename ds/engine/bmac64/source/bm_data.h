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

/* ---- weapon feel and the unarmed view model (all read by the renderer) ---- */
#define RECOIL_TICKS 6       /* frames the in-hand weapon kicks for after a shot */
#define RECOIL_RISE 0.20f    /* how far the muzzle climbs at the peak of the kick */
#define RELOAD_DIP 0.55f     /* how far the weapon drops while reloading */
#define HAND_REST_Y 196      /* HUD height of the resting fists when unarmed */
#define HAND_REST_L 108      /* HUD x of the left fist at rest */
#define HAND_REST_R 212      /* HUD x of the right fist at rest */
#define HAND_REACH 52        /* how far a punch throws the fist across the screen */
#define CAM_DIST 5.2f        /* third-person camera: distance behind, height, shoulder offset */
#define CAM_H 3.3f
#define CAM_SIDE 0.7f

/* ---- weapons: a UNSC / Covenant arsenal. Every field is read by the game, not decoration.
 * kind: WK_BULLET hitscan, WK_ROCKET a slow rocket with a blast, WK_NEEDLE a needler shard that homes a little
 *       (7 shards on one target supercombine), WK_PLASMA a blue bolt with a small blast.
 * burst: shots per trigger pull (0 or 1 = single). zoom: C-down shows a scope overlay and tightens the group.
 * heat: overheat added per shot (0 = the gun uses magazines, >0 = the gun vents instead of reloading).
 * splash / splashr: blast damage and radius on a hit (rockets, needles, plasma, the sword's shockwave). ---- */
enum { W_FISTS = 0, W_MA5B, W_BR55, W_M6D, W_M90, W_SRS99, W_M41, W_M7, W_NEEDLER, W_PLASMA, W_SWORD, W_COUNT };
enum { WK_BULLET, WK_ROCKET, WK_NEEDLE, WK_PLASMA };
typedef struct { const char *name; float dmg; int rate, mag, reserve; float spread; int pellets; float range; int autofire, reload; int burst, kind, zoom, heat; float splash, splashr; } WeaponDef;
static const WeaponDef WEAPONS[W_COUNT] = {
    { "FISTS",       0.0f,  0,   0,   0, 0.000f, 1,  0.0f, 0,   0, 0, WK_BULLET, 0, 0,  0.0f, 0.0f },
    { "MA5B AR",     1.8f,  4,  60, 240, 0.045f, 1, 40.0f, 1,  95, 0, WK_BULLET, 0, 0,  0.0f, 0.0f },
    { "BR55 BATTLE", 3.2f,  7,  36, 144, 0.010f, 1, 55.0f, 0,  85, 3, WK_BULLET, 1, 0,  0.0f, 0.0f },
    { "M6D MAGNUM",  6.5f, 22,  12,  72, 0.012f, 1, 45.0f, 0,  65, 0, WK_BULLET, 1, 0,  0.0f, 0.0f },
    { "M90 SHOTGUN", 1.5f, 40,   8,  40, 0.170f, 8, 16.0f, 0, 110, 0, WK_BULLET, 0, 0,  0.0f, 0.0f },
    { "SRS99 SNIPER",21.0f,70,   4,  28, 0.001f, 1, 90.0f, 0, 120, 0, WK_BULLET, 1, 0,  0.0f, 0.0f },
    { "M41 SPNKR",  24.0f, 60,   2,   8, 0.010f, 1, 70.0f, 0, 150, 0, WK_ROCKET, 0, 0, 26.0f, 5.2f },
    { "M7 SMG",      1.1f,  3,  60, 240, 0.090f, 1, 22.0f, 1,  80, 0, WK_BULLET, 0, 0,  0.0f, 0.0f },
    { "NEEDLER",     1.6f,  7,  24,  96, 0.050f, 1, 32.0f, 1, 100, 0, WK_NEEDLE, 0, 0,  9.0f, 3.0f },
    { "PLASMA RIFLE",2.2f,  8, 100,   0, 0.030f, 1, 30.0f, 1,   0, 0, WK_PLASMA, 0, 7,  3.5f, 1.8f },
    { "ENERGY SWORD",0.0f,  0,   0,   0, 0.000f, 1,  0.0f, 0,   0, 0, WK_BULLET, 0, 0,  0.0f, 0.0f },
};
#define NEEDLE_FUSE 7        /* shards on one target before the needler supercombines */
#define HEAT_MAX 100         /* plasma rifle heat before it vents */
#define OVERHEAT_TICKS 110

/* ---- melee: the same move book the studio engine ships (kit/nrarcade.js A.MELEE), so the N64 version and the
 * browser/desktop version play the same hand-to-hand game. Four limbs, Tekken style: 1 = Z left punch,
 * 2 = A right punch, 3 = C-left left kick, 4 = C-right right kick; f (C-up) and d (C-down) go in front of a
 * button, holding back (stick down) guards, 1+2 is the suplex and b+1+3 is the parry. Each row names the move
 * that follows it in the ten-hit string when the matching limb lands inside COMBO_WINDOW.
 *   cmd      the fighting-game notation the start menu prints (1 2 3 4 limbs, f/d/b prefixes, 1+2 together)
 *   limb     the button the ten-hit string expects on this row
 *   hits     the hit level the move list prints: h high, m mid, l low, t throw, - none
 *   dmg, reach, arc (radians either side of facing), frames the blow lasts, stun ticks, launch (knock into the air),
 *   lunge (step-in per tick), low (goes under a guard), knockdown, parry (catches a blow), air (juggle tool),
 *   stringOnly (only reachable through the string, not by its command). */
enum { M_JAB, M_STRAIGHT, M_HOOK, M_UPPER, M_ELBOW, M_FRONT, M_KNEE, M_LAUNCH, M_LOW, M_ROUND, M_SWEEP, M_THROW, M_PARRY, M_FINISH, M_COUNT };
typedef struct { const char *name, *cmd, *limb, *hits; float dmg, reach, arc, lunge; int frames, stun, launch, next, low, knockdown, parry, air, stringOnly; } MeleeDef;
static const MeleeDef MELEE[M_COUNT] = {
    { "JAB",           "1",     "1",   "h", 2.2f, 2.2f, 0.55f, 0.05f,  9,  0,  0, M_STRAIGHT, 0, 0, 0, 0, 0 },
    { "STRAIGHT",      "2",     "2",   "h", 2.9f, 2.3f, 0.50f, 0.07f, 11,  0,  0, M_HOOK,     0, 0, 0, 0, 0 },
    { "HOOK",          "f+1",   "1",   "h", 3.4f, 2.1f, 0.52f, 0.07f, 13, 10,  0, M_ELBOW,    0, 0, 0, 0, 0 },
    { "UPPERCUT",      "f+2",   "2",   "m", 5.4f, 2.1f, 0.60f, 0.05f, 18, 45, 46, M_FINISH,   0, 0, 0, 0, 0 },
    { "ELBOW",         "d+2",   "2",   "m", 3.8f, 1.9f, 0.46f, 0.04f, 15, 24,  0, M_KNEE,     0, 0, 0, 0, 0 },
    { "LEFT KICK",     "3",     "3",   "m", 3.4f, 2.6f, 0.50f, 0.06f, 14, 14,  0, M_KNEE,     0, 0, 0, 0, 0 },
    { "KNEE",          "f+3",   "3",   "m", 3.1f, 2.0f, 0.48f, 0.06f, 14,  0, 34, M_ROUND,    0, 0, 0, 0, 1 },
    { "KNEE LAUNCHER", "f+3",   "3",   "m", 3.2f, 2.0f, 0.48f, 0.06f, 20,  0, 46, M_LOW,      0, 0, 0, 0, 0 },
    { "LOW KICK",      "d+3",   "3",   "l", 2.4f, 2.5f, 0.65f, 0.05f, 12,  0,  0, M_SWEEP,    1, 0, 0, 0, 0 },
    { "ROUNDHOUSE",    "4",     "4",   "m", 4.2f, 2.8f, 0.50f, 0.06f, 16, 20,  0, M_LOW,      0, 0, 0, 0, 0 },
    { "LEG SWEEP",     "d+4",   "4",   "l", 3.6f, 2.8f, 0.70f, 0.03f, 18, 55,  0, M_UPPER,    1, 1, 0, 0, 0 },
    { "SUPLEX",        "1+2",   "1+2", "t", 9.0f, 1.7f, 0.90f, 0.00f, 26, 70, 40, M_JAB,      0, 1, 0, 0, 0 },
    { "PARRY",         "b+1+3", "1+3", "-", 0.0f, 2.4f, 0.80f, 0.00f, 10,  0,  0, M_JAB,      0, 0, 1, 0, 0 },
    { "10-HIT FINISHER", "1+2", "1+2", "m", 8.0f, 2.3f, 0.70f, 0.03f, 24, 60, 58, M_JAB,      0, 1, 0, 0, 1 },
};
/* the ten-hit string, in order: the `next` fields above walk it, and the move list prints its limb buttons */
#define COMBO_WINDOW 24      /* ticks after a blow in which the next limb press chains into the next hit */
#define COMBO_BONUS 0.20f    /* extra damage per hit already landed in the chain */
#define JUGGLE_SCALE 0.78f   /* each extra air hit does less: the Tekken juggle rule */
#define SWORD_MULT 2.6f      /* energy sword hits this much harder than fists */
#define SWORD_REACH 1.4f     /* ... and lunges this much further */
#define BLOCK_CUT 3          /* damage divider while C-down guards */

/* ---- enemies: name, hp, speed, shoot range, fire rate (ticks), bullet damage, bullets per shot, accuracy 0..1, height scale, colours ---- */
enum { E_GRUNT, E_HEAVY, E_SNIPER, E_KANE, E_TYPES };
typedef struct { const char *name; int hp; float speed, range; int rate, dmg, pellets; float acc, scale; int body[3], pants[3], head[3]; } EType;
static const EType ETYPES[E_TYPES] = {
    { "SOLDIER", 4,  0.040f, 16.0f, 30,  5, 1, 0.55f, 1.00f, { 12, 14, 8 },  { 9, 10, 6 },  { 22, 17, 13 } },
    { "HEAVY",   9,  0.026f, 11.0f, 52,  4, 3, 0.45f, 1.18f, { 8, 8, 10 },   { 6, 6, 8 },   { 20, 15, 11 } },
    { "SNIPER",  3,  0.020f, 34.0f, 105, 22, 1, 0.80f, 1.00f, { 6, 10, 6 },  { 5, 8, 5 },   { 22, 17, 13 } },
    { "COL. KANE", 44, 0.034f, 20.0f, 22, 7, 1, 0.60f, 1.12f, { 20, 4, 4 },  { 8, 3, 3 },   { 24, 19, 15 } },
};

/* ---- cast: body, trousers, skin, hair/helmet colours (muted combat fatigues, not pixels) ---- */
enum { C_BMAC, C_RUIZ, C_DOYLE, C_KANE, C_COUNT };
typedef struct { const char *name; int body[3], pants[3], skin[3], hair[3]; } CastDef;
static const CastDef CAST[C_COUNT] = {
    { "BMAC",      { 12, 17, 9 },  { 10, 11, 7 }, { 21, 15, 11 }, { 9, 10, 8 } },
    { "SGT. RUIZ", { 15, 14, 8 },  { 11, 11, 7 }, { 20, 14, 10 }, { 8, 9, 6 } },
    { "DOYLE",     { 12, 13, 14 }, { 9, 10, 11 }, { 24, 18, 14 }, { 7, 8, 6 } },
    { "COL. KANE", { 17, 6, 5 },   { 9, 5, 5 },   { 22, 16, 12 }, { 4, 4, 4 } },
};

/* ---- themes (one per mission): modern-warfare grade, i.e. desaturated dirt, olive, dust and haze, a hot sun.
 * Nothing here is a cartoon primary colour; the fog is matched to the sky so distance reads as dust, not paint. ---- */
typedef struct { const char *name; int sky0[3], sky1[3], fog[3], floorA[3], floorB[3], wall[3], wallLow[3], crate[3], bag[3], accent[3], sun[3]; int sunx, suny; float fogk; } ThemeDef;
static const ThemeDef THEMES[4] = {
    { "BEACH COMPOUND", { 6, 10, 19 }, { 24, 20, 14 }, { 19, 17, 13 }, { 18, 16, 11 }, { 16, 14, 10 }, { 15, 15, 13 }, { 10, 10, 9 },  { 12, 10, 6 },  { 16, 14, 9 },  { 24, 9, 5 },   { 30, 26, 18 }, 215, 92, 0.0135f },
    { "DARK HANGAR",    { 3, 4, 6 },   { 10, 11, 12 }, { 7, 8, 9 },    { 9, 9, 9 },    { 7, 8, 8 },    { 11, 12, 12 }, { 14, 13, 7 },  { 8, 9, 7 },    { 11, 11, 9 },  { 18, 16, 7 },  { 17, 18, 20 }, 70, 50, 0.0165f },
    { "BLACK FILE",     { 5, 6, 10 },  { 13, 14, 16 }, { 10, 11, 13 }, { 10, 10, 11 }, { 9, 9, 10 },   { 16, 16, 15 }, { 11, 11, 11 }, { 10, 8, 6 },   { 14, 13, 10 }, { 9, 12, 17 },  { 21, 22, 23 }, 240, 40, 0.0145f },
    { "LAST LIGHT",     { 8, 6, 12 },  { 25, 15, 11 }, { 18, 12, 10 }, { 12, 9, 6 },   { 11, 8, 5 },   { 13, 11, 8 },  { 8, 7, 5 },    { 11, 9, 6 },   { 15, 13, 9 },  { 26, 13, 5 },  { 30, 21, 12 }, 160, 112, 0.0140f },
};

/* ---- missions: layout style (0 scatter, 1 hangar ring, 2 office rooms, 3 trenches), size in cells, enemy counts, goal flags, guns near the start ---- */
typedef struct { const char *name, *brief; int layout, size, soldiers, heavies, snipers, boss, need_kill, need_intel, need_exit; int find[2]; const char *areas[4]; unsigned seed; } MissionDef;
static const MissionDef MISSIONS[4] = {
    { "INSERTION",   "CLEAR THE COMPOUND. EXTRACT.", 0, 32, 10, 0, 0, 0, 1, 0, 1, { W_M6D, W_MA5B },   { "BEACH LANDING", "COMPOUND GATE", "COURTYARD", "EXTRACTION" }, 1111u },
    { "DARK HANGAR", "ELIMINATE THE GARRISON. NO SURVIVORS.",           1, 34, 11, 3, 0, 0, 1, 0, 0, { W_M7, W_M90 },    { "TRUCK YARD", "HANGAR DOOR", "FLIGHT DECK", "REAR EXIT" },   2222u },
    { "BLACK FILE",  "RECOVER THE INTEL, THEN EXTRACT.",      2, 36, 11, 3, 2, 0, 0, 1, 1, { W_MA5B, W_BR55 },      { "PERIMETER FENCE", "OFFICE BLOCK", "RECORDS ROOM", "ROOFTOP" }, 3333u },
    { "LAST LIGHT",  "REACH THE COMMAND POST. KILL KANE.",      3, 38, 12, 4, 2, 1, 1, 0, 1, { W_SRS99, W_M41 }, { "TRENCHES", "MOTOR POOL", "COMMAND POST", "HELIPAD" },    4444u },
};

/* ---- story text: max 38 characters per line ---- */
static const char *STORY_PROLOGUE[] = {
    "BMAC RODE CONVOY FOR A PRIVATE",
    "SECURITY COMPANY. GOOD PAY, NO",
    "QUESTIONS, AND A BAD NIGHT COMING.",
    "",
    "THE TRANSPORT WENT DOWN OFF THE COAST.",
    "BMAC WOKE UP ON THE SAND. NO GUN. NO",
    "RADIO. NO IDEA HOW HE GOT HERE.",
    "",
    "SGT. RUIZ AND DOYLE DRAGGED HIM OUT OF",
    "THE SURF. THE ISLAND BELONGS TO",
    "COLONEL KANE NOW, AND KANE SOLD THE",
    "COMPANY'S CONVOY ROUTES TO THE HIGHEST",
    "BIDDER.",
    "",
    "BMAC IS NO SOLDIER. BUT HE HAS FISTS,",
    "A BIG MOUTH, AND NOWHERE ELSE TO GO.",
    0 };
#define STORY_PROLOGUE_N 16  /* lines drawn: the prologue screen has room for every one */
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
