/* RICHMOND 64 - the game's data: types, limits and the live tables.
 *
 * Nothing in this file is the game any more. Every district, street, car, gun, crew, job, colour, rule and line of
 * text is loaded at boot by rich_data_init() from the game data block:
 *   - the block the studio editor writes into the ROM ('NRGDATA1' slot, sections 'RG64' + 'RGST'), or
 *   - the generated defaults in rich_default.h (tools/gen_richmond64_defaults.js from kit/nrrichmond64.js),
 * so the built-in game and an exported project take exactly the same code path.
 *
 * The engine's own shape stays compile-time and is not game data: the grid (CW x CH cells of CELL metres), the
 * block period, collision radii of the player body, the six traffic paint colours and the sprint timers.
 *
 * Byte layout of 'RG64'/'RGST' is defined by kit/nrrichmond64.js encode()/encodeStory() and documented in
 * ds/docs/RICHMOND64_DATA_FORMAT.md. Colours are RGB 0..31 (15-bit), lengths are metres.
 */
#ifndef RICH_DATA_H
#define RICH_DATA_H
#include <string.h>

/* ---- the world's shape (compile-time: this is the engine, not the game) ---- */
#define CW 100                 /* city cells across (x) */
#define CH 100                 /* city cells up (z) */
#define CELL 10.0f             /* metres per cell: 100 x 10 = 1 km of Richmond either way */
#define CITY_SPAN (CW * CELL)
#define BLOCK_PERIOD 6         /* every 6th row/column of cells is a street: a 60 m block */
#define BLDG_MARGIN 1          /* sidewalk cells between the kerb and a building */

enum { CT_ROAD, CT_WALK, CT_BLOCK, CT_PARK, CT_LOT, CT_WATER, CT_GRASS };

/* ---- limits of one game data block (kit/nrrichmond64.js MAX_*) ---- */
#define MAX_DISTRICTS 10
#define MAX_WEAPONS 6
#define MAX_TYPES 6
#define MAX_JOBS 10
#define MAX_STREETS 10
#define MAX_CAST 12            /* people records in the game data */
#define CAST_LINE 27           /* one line of dialogue per person */
#define MAX_TRACKS 6           /* car-radio tracks in the story section */
#define PED_MAX 16             /* people slots allocated; how many walk is a rule */
#define TRAFFIC_MAX 20         /* traffic slots allocated; how many drive is a rule */
#define ENEMY_MAX 20           /* crew slots allocated; how many exist is a rule */
#define RICH_LINE 40           /* story line record */
#define RICH_BRIEF 68          /* job briefing record */
#define MAX_PROLOGUE 12
#define MAX_RADIO 8
#define MAX_ENDING 10
#define RICH_TEXT 16           /* name buffers */

/* ---- the records, in the block's own order ---- */
typedef struct { char name[RICH_TEXT]; int x0, y0, x1, y1, kind, hmin, hmax; int wall[3], roof[3], trim[3]; } DistrictDef;
typedef struct { char name[RICH_TEXT]; float vtop, accel, brake, grip, amax, steer, mass; int body[3], roof[3], trim[3]; } CarDef;
typedef struct { char name[RICH_TEXT]; float dmg; int rate, mag, reserve; float spread; int pellets; float range; int autofire, reload; } WeaponDef;
typedef struct { char name[RICH_TEXT]; int hp; float speed, range; int rate, dmg, pellets; float acc, scale; int gun; int body[3], pants[3], skin[3], hair[3]; } EType;
/* kind: JOB_GETAWAY (collect the crew, then the drop) or JOB_SHAKEDOWN (start hot, cool the heat to win) */
typedef struct { char name[RICH_TEXT]; int px, pz, dx, dz, enemies, seconds, kind, contact; } JobDef;
enum { JOB_GETAWAY, JOB_SHAKEDOWN };
typedef struct { int body[3], stripe[3], light[3]; } PoliceDef;
/* a person from the studio's own games: four colours, whether they walk the street, and the one line they say */
typedef struct { char name[RICH_TEXT]; int body[3], pants[3], skin[3], hair[3]; int role; char line[CAST_LINE]; } CastDef;
enum { CAST_CROWD, CAST_CREW };
typedef struct {
    int sky0[3], sky1[3], fog[3], road[3], walkA[3], walkB[3], grass[3], water[3], lane[3];
    float fogk;
} LookDef;

/* ---- the live game: filled by rich_data_init() before anything reads it ---- */
static DistrictDef DISTRICTS[MAX_DISTRICTS]; static int DIST_COUNT;
static CarDef CARS[1]; static int CAR_COUNT;
static WeaponDef WEAPONS[MAX_WEAPONS]; static int WEAPON_COUNT;
static EType ETYPES[MAX_TYPES]; static int CREW_COUNT;
static JobDef JOBS[MAX_JOBS]; static int JOB_COUNT;
static LookDef LOOK;
static PoliceDef POLICE;
static CastDef YOU;                          /* the driver you play */
static CastDef CAST[MAX_CAST]; static int CAST_COUNT;
static char RADIO_STATION[RICH_TEXT + 8];
static char RADIO_TRACKS[MAX_TRACKS][RICH_LINE]; static int TRACK_COUNT;
static char STREET_EW[MAX_STREETS][RICH_TEXT], STREET_NS[MAX_STREETS][RICH_TEXT]; static int STREET_COUNT;
static char RICH_TITLE[RICH_TEXT + 8];

/* story text, one fixed record per line so nothing points into the cartridge slot */
static char STORY_PROLOGUE[MAX_PROLOGUE][RICH_LINE]; static int PROLOGUE_COUNT;
static char STORY_RADIO[MAX_RADIO][RICH_LINE]; static int RADIO_COUNT;
static char STORY_ENDING[MAX_ENDING][RICH_LINE]; static int ENDING_COUNT;
static char JOB_BRIEF[MAX_JOBS][RICH_BRIEF];

/* ---- the rules: one float table, indexed by the ids in kit/nrrichmond64.js C.RULES ---- */
static float RUL[64];
#define R_CAR_HP        RUL[1]
#define R_CAR_SMOKE     RUL[2]
#define R_CAR_RADIUS    RUL[3]
#define R_CAR_LEN       RUL[4]
#define R_TRAFFIC_N     RUL[5]
#define R_TRAFFIC_SPEED RUL[6]
#define R_DRIFT_GRIP    RUL[7]
#define R_ROAD_GRIP     RUL[8]
#define R_OFFROAD_GRIP  RUL[9]
#define R_ROAD_AMAX     RUL[10]
#define R_OFFROAD_AMAX  RUL[11]
#define R_SLIDE_BLEED   RUL[12]
#define R_WRECK_IMPACT  RUL[13]
#define R_STALL_TIME    RUL[14]
#define R_NITRO_MUL     RUL[15]
#define R_P_SPEED       RUL[16]
#define R_P_SPRINT      RUL[17]
#define R_P_HP          RUL[18]
#define R_P_SHIELD      RUL[19]
#define R_SHIELD_DELAY  RUL[20]
#define R_SHIELD_RATE   RUL[21]
#define R_AUTOAIM       RUL[22]
#define R_ENTER_DIST    RUL[23]
#define R_CAM_DIST      RUL[24]
#define R_CAM_H         RUL[25]
#define R_JOB_BONUS     RUL[26]
#define R_KILL_SCORE    RUL[27]
#define R_RESCUE_TIME   RUL[28]
#define R_MAX_ENEMIES   RUL[29]
#define R_MARKER        RUL[30]
#define R_TRAFFIC_HP    RUL[31]
#define R_AMMO_DROP     RUL[32]
/* the police: heat is 0..100 and rises while you speed or drop crews */
#define R_HEAT_SPEED    RUL[33]
#define R_HEAT_RATE     RUL[34]
#define R_HEAT_KILL     RUL[35]
#define R_HEAT_COOL     RUL[36]
#define R_COP_N         RUL[37]
#define R_COP_SPEED     RUL[38]
#define R_COP_ACCEL     RUL[39]
#define R_COP_HP        RUL[40]
#define R_COP_RAM       RUL[41]
#define R_BUST_TIME     RUL[42]
#define R_BUST_DIST     RUL[43]
#define R_HEAT_START    RUL[44]
/* the street: the crowd walking the sidewalks, and the wanted stars */
#define R_PED_N         RUL[45]
#define R_PED_SPEED     RUL[46]
#define R_PED_HEAT      RUL[47]
#define R_STAR_HEAT     RUL[48]
/* corners and traffic: how often the crowd turns a corner, how far down the street they look for a gap, and how
 * long they will stand at a kerb before crossing anyway */
#define R_PED_TURN      RUL[49]
#define R_PED_GAP       RUL[50]
#define R_PED_WAIT      RUL[51]
/* traffic: how many metres short of a pedestrian already out in the crosswalk a car gives way, and how far behind a
 * slower or stopped car it follows before queueing up behind it */
#define R_TRAFFIC_YIELD RUL[52]
#define R_TRAFFIC_QUEUE RUL[53]

/* the names the game code was written against, now read from the loaded tables */
#define NDISTRICTS  DIST_COUNT
#define W_COUNT     WEAPON_COUNT
#define E_TYPES     CREW_COUNT
#define NJOBS       JOB_COUNT
#define NCARS       CAR_COUNT
#define NSTREETS    STREET_COUNT
#define CAR_HP          ((int)R_CAR_HP)
#define CAR_SMOKE_HP    ((int)R_CAR_SMOKE)
#define CAR_RADIUS      R_CAR_RADIUS
#define CAR_LEN         R_CAR_LEN
#define TRAFFIC_N       ((int)R_TRAFFIC_N)
#define TRAFFIC_SPEED   R_TRAFFIC_SPEED
#define DRIFT_GRIP      R_DRIFT_GRIP
#define ROAD_GRIP       R_ROAD_GRIP
#define OFFROAD_GRIP    R_OFFROAD_GRIP
#define ROAD_AMAX       R_ROAD_AMAX
#define OFFROAD_AMAX    R_OFFROAD_AMAX
#define SLIDE_BLEED     R_SLIDE_BLEED
#define WRECK_IMPACT    R_WRECK_IMPACT
#define STALL_TIME      R_STALL_TIME
#define P_SPEED         R_P_SPEED
#define P_SPRINT        R_P_SPRINT
#define P_HP            ((int)R_P_HP)
#define P_SHIELD        ((int)R_P_SHIELD)
#define SHIELD_DELAY    ((int)R_SHIELD_DELAY)
#define SHIELD_RATE     R_SHIELD_RATE
#define AUTOAIM         R_AUTOAIM
#define ENTER_DIST      R_ENTER_DIST
#define CAM_DIST        R_CAM_DIST
#define CAM_H           R_CAM_H
#define JOB_BONUS       ((int)R_JOB_BONUS)
#define KILL_SCORE      ((int)R_KILL_SCORE)
#define RESCUE_TIME     R_RESCUE_TIME
#define MARKER_PICKUP   R_MARKER
#define MARKER_DROP     R_MARKER

/* ---- you on foot: the engine's own body, not a rule ---- */
#define P_RADIUS 0.42f
#define COPS_MAX 6             /* patrol-car slots allocated; how many drive is R_COP_N */
#define SPRINT_TICKS 120
#define SPRINT_COOL 180
#define CAM_LOOK 1.3f

/* the six traffic paints, engine-side (the game data does not carry them): body colours only, no names */
static const int TRAFFIC_BODY[6][3] = { { 8, 9, 12 }, { 20, 20, 22 }, { 22, 6, 6 }, { 6, 10, 20 }, { 18, 16, 6 }, { 10, 18, 12 } };

/* which gun a crew carries is ETYPES[i].gun, an index into WEAPONS; the starting gun each run is job order */
enum { W_PISTOL = 0, W_SMG, W_RIFLE, W_SHOTGUN };
enum { E_THUG = 0, E_HEAVY, E_SNIPER };
#endif
