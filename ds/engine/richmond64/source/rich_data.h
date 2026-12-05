/* RICHMOND 64 - every tunable number, district, car, gun, enemy and line of text lives in this one file.
 * Change a number, rebuild, and the game changes: no logic code needs touching.
 *   DISTRICTS - the shape of Richmond: name, cell rectangle, building height range and colours
 *   CARS      - the getaway car and the traffic (top speed, acceleration, grip, brake, weight)
 *   WEAPONS   - the guns (damage, fire rate, magazine, spread, pellets, reach, auto)
 *   ETYPES    - the crews who come after you (health, speed, range, accuracy, size, colours)
 *   JOBS      - the five runs: pickup corner, drop corner, how many enemies, the clock
 *   STORY     - prologue, radio calls, endings
 * World units are metres. One city cell is CELL metres, so the map is 1 km x 1 km.
 * Colours are RGB 0..31 (15-bit), like the rest of the kit's N64 engines. */
#ifndef RICH_DATA_H
#define RICH_DATA_H

/* ---- the city ---- */
#define CW 100                 /* city cells across (x) */
#define CH 100                 /* city cells up (z) */
#define CELL 10.0f             /* metres per cell: 100 x 10 = 1 km of Richmond either way */
#define CITY_SPAN (CW * CELL)
#define BLOCK_PERIOD 6         /* every 6th row/column of cells is a street: a 60 m block */
#define BLDG_MARGIN 1          /* sidewalk cells between the kerb and a building */

enum { CT_ROAD, CT_WALK, CT_BLOCK, CT_PARK, CT_LOT, CT_WATER, CT_GRASS };

typedef struct {
    const char *name;
    int x0, y0, x1, y1;        /* cell rectangle, x1/y1 exclusive */
    int kind;                  /* 0 = normal city blocks, 1 = open grass (no blocks), 2 = water, 3 = low blocks */
    int hmin, hmax;            /* building height range in metres (0 = no buildings) */
    int wall[3], roof[3], trim[3];
} DistrictDef;

/* First match wins; the last row has no bounds so it always matches. */
static const DistrictDef DISTRICTS[] = {
    /* EKU's campus on the north side: low brick halls and big lawns */
    { "EKU CAMPUS",   10, 2,  58, 26, 3,  9, 17, { 19, 8, 4 },  { 11, 5, 3 },  { 25, 22, 16 } },
    /* Miller Park / the fairgrounds */
    { "MILLER PARK",  58, 2,  92, 20, 1,  0, 0,  { 8, 17, 6 },  { 8, 17, 6 },  { 14, 20, 10 } },
    /* the Kentucky River and its banks on the far west */
    { "KENTUCKY RIVER", 0, 0,  8, 100, 2, 0, 0,  { 5, 11, 19 }, { 5, 11, 19 }, { 9, 16, 24 } },
    /* Bybee Pottery / the industrial east */
    { "EAST INDUSTRIAL", 72, 55, 100, 100, 3, 10, 20, { 17, 16, 14 }, { 10, 10, 10 }, { 24, 20, 8 } },
    /* the south end: houses, churches, the ball fields */
    { "SOUTH END",    8, 66, 74, 100, 3,  6, 11, { 20, 17, 13 }, { 9, 9, 11 },  { 16, 20, 12 } },
    /* everything else is downtown Richmond along Main Street */
    { "DOWNTOWN",     0, 0,  100, 100, 0, 18, 46, { 16, 13, 12 }, { 9, 9, 10 },  { 28, 24, 14 } },
};
#define NDISTRICTS ((int)(sizeof DISTRICTS / sizeof DISTRICTS[0]))

/* street names for the part of town you are in (the HUD shows the nearest cross street) */
static const char *STREET_EW[] = { "MAIN ST", "WATER ST", "IRVINE ST", "LANCASTER AVE", "2ND ST", "3RD ST", "4TH ST", "KEENELAND DR", "BOGGS LN", "BARNES MILL RD" };
static const char *STREET_NS[] = { "1ST ST", "2ND ST", "3RD ST", "ESTILL AVE", "COLLINS ST", "MAPLE AVE", "CHESTNUT ST", "UNIVERSITY DR", "GIBSON BAY RD", "TATES CREEK RD" };
#define NSTREETS 10

/* ---- the car ---- */
typedef struct { const char *name; float vtop, accel, brake, grip, amax, steer, mass; int body[3], roof[3], trim[3]; } CarDef;
/* vtop m/s, accel m/s^2 at rest, brake m/s^2, grip 0..2 (how fast the tyres pull the travel line to the nose),
 * amax m/s^2 lateral limit, steer rad/s of nose turn at low speed, mass only changes how heavy a hit feels */
static const CarDef CARS[] = {
    { "MUSTANG GT", 44.0f, 10.5f, 24.0f, 1.00f, 26.0f, 1.85f, 1.00f, { 26, 6, 4 },  { 9, 9, 10 }, { 31, 27, 8 } },
};
#define NCARS ((int)(sizeof CARS / sizeof CARS[0]))

/* traffic colours (body, roof) and top speeds for the NPC cars */
static const int TRAFFIC_BODY[6][3] = { { 8, 9, 12 }, { 20, 20, 22 }, { 22, 6, 6 }, { 6, 10, 20 }, { 18, 16, 6 }, { 10, 18, 12 } };
#define TRAFFIC_N 14           /* cars on the road at once */
#define TRAFFIC_SPEED 11.0f    /* m/s, a steady 25 mph */
#define CAR_RADIUS 1.35f       /* half width used for driving into things */
#define CAR_LEN 4.6f
#define CAR_HP 260
#define CAR_SMOKE_HP 90        /* below this the car smokes */

/* the getaway handling model (see ds/docs/GET_AWAY_DRIVERS_HANDLING.md) */
#define DRIFT_GRIP 1.7f        /* tyre stiffness while the handbrake is held */
#define ROAD_GRIP 7.5f         /* tyre stiffness on asphalt */
#define OFFROAD_GRIP 3.2f      /* grass, park, lot */
#define ROAD_AMAX 1.00f        /* lateral grip multiplier on asphalt */
#define OFFROAD_AMAX 0.62f
#define SLIDE_BLEED 1.7f       /* how much speed a slide costs per second */
#define WRECK_IMPACT 7.5f      /* closing speed (m/s) into a wall that wrecks the car */
#define STALL_TIME 1.1f        /* seconds the engine is dead after a wreck */
#define NITRO_MUL 1.18f

/* ---- you on foot ---- */
#define P_RADIUS 0.42f
#define P_SPEED 4.0f           /* m/s walking */
#define P_SPRINT 7.0f
#define P_HP 100
#define P_SHIELD 50
#define SHIELD_DELAY 120       /* ticks without a hit before the vest refills */
#define SHIELD_RATE 0.30f
#define SPRINT_TICKS 120
#define SPRINT_COOL 180
#define AUTOAIM 0.20f          /* radians either side of facing a shot may bend to an enemy */
#define ENTER_DIST 4.2f        /* how close you must be to get in the car */
#define CAM_DIST 7.5f          /* chase camera */
#define CAM_H 3.4f
#define CAM_LOOK 1.3f

/* ---- guns: name, damage, ticks between shots, magazine, reserve, spread (rad), pellets, range (m), auto, reload ticks ---- */
enum { W_PISTOL = 0, W_SMG, W_RIFLE, W_SHOTGUN, W_COUNT };
typedef struct { const char *name; float dmg; int rate, mag, reserve; float spread; int pellets; float range; int autofire; int reload; } WeaponDef;
static const WeaponDef WEAPONS[W_COUNT] = {
    { "GLOCK 19", 2.0f, 14,  15,  90, 0.022f, 1, 34.0f, 0, 52 },
    { "MP5 SMG",  1.3f,  5,  30, 180, 0.060f, 1, 26.0f, 1, 68 },
    { "AR-15",    2.6f,  7,  30, 150, 0.028f, 1, 52.0f, 1, 76 },
    { "MOSSBERG", 1.5f, 32,   6,  42, 0.170f, 7, 16.0f, 0, 92 },
};
/* which gun the crews carry, as an index into WEAPONS */
#define ENEMY_GUN_THUG W_PISTOL
#define ENEMY_GUN_HEAVY W_SHOTGUN
#define ENEMY_GUN_SNIPER W_RIFLE

/* ---- the crews: hp, speed m/s, shoot range m, fire rate ticks, damage, pellets, accuracy 0..1, height, colours ---- */
enum { E_THUG, E_HEAVY, E_SNIPER, E_TYPES };
typedef struct { const char *name; int hp; float speed, range; int rate, dmg, pellets; float acc, scale; int body[3], pants[3], skin[3], hair[3]; } EType;
static const EType ETYPES[E_TYPES] = {
    { "RUNNER",  5,  4.6f, 22.0f, 34,  4, 1, 0.50f, 1.00f, { 17, 12, 6 }, { 8, 8, 12 }, { 24, 18, 13 }, { 3, 3, 4 } },
    { "BRUISER", 12, 3.2f, 15.0f, 55,  9, 4, 0.40f, 1.20f, { 9, 9, 11 },  { 6, 6, 8 },  { 20, 15, 11 }, { 5, 4, 3 } },
    { "SHARPSHOT", 4, 2.6f, 46.0f, 110, 16, 1, 0.80f, 1.00f, { 6, 12, 8 },  { 5, 9, 6 },  { 22, 17, 13 }, { 20, 14, 6 } },
};
#define MAX_ENEMIES 14

/* ---- the jobs: pickup corner (cell), drop corner (cell), enemies to spawn, seconds on the clock, briefing ---- */
typedef struct { const char *name, *brief; int px, pz, dx, dz, enemies, seconds; } JobDef;
static const JobDef JOBS[] = {
    { "FIRST RUN",    "CREW'S AT MAIN AND 2ND. GET THEM TO THE SOUTH END.",        45, 45, 30, 75, 5,  210 },
    { "EAST BOUND",   "THEY MADE THE SOUTH END. RUN THEM TO BYBEE POTTERY.",       30, 75, 85, 80, 7,  210 },
    { "CAMPUS RUN",   "DROP AT EKU. THEN PICK UP THE BRIEFCASE ON COLLINS.",       85, 80, 25, 20, 8,  240 },
    { "RIVER ROAD",   "BRIEFCASE IS HOT. GET IT OUT OF DOWNTOWN, WEST SIDE.",      25, 20, 45, 55, 9,  240 },
    { "LAST LIGHT",   "THE BUYERS ARE AT MAIN AND WATER. END THIS.",               45, 55, 55, 30, 12, 270 },
};
#define NJOBS ((int)(sizeof JOBS / sizeof JOBS[0]))

/* ---- story text: max 38 characters per line ---- */
static const char *STORY_PROLOGUE[] = {
    "RICHMOND, KENTUCKY. POPULATION 36,000.",
    "ONE CAR. FIVE RUNS. NO CLEAN EXITS.",
    "",
    "YOU DRIVE. THE CREW RIDES SHOTGUN AND",
    "DOES THE TALKING WITH THEIR GUNS.",
    "",
    "MAIN STREET TO THE BYBEE POTTERY WORKS,",
    "AND BACK BEFORE THE CLOCK RUNS OUT.",
    0
};
static const char *STORY_RADIO[] = {
    "CREW: NICE DRIVING. PICKUP'S LIVE.",
    "CREW: THAT'S THEM ON THE CORNER!",
    "CREW: I'M HIT! KEEP MOVING!",
    "CREW: THE CAR'S SMOKING, WATCH IT!",
    "CREW: DROP'S CLEAR. GO GO GO!",
    "CREW: THEY BROUGHT HEAVIES. MOVE!"
};
static const char *STORY_ENDING[] = {
    "THE BUYERS NEVER MADE MAIN STREET.",
    "THE BRIEFCASE WENT IN THE CUMBERLAND.",
    "",
    "RICHMOND WENT BACK TO BEING QUIET.",
    "",
    "THE CAR NEEDS A NEW PAINT JOB.",
    "THE END",
    0
};

/* ---- look ---- */
typedef struct { const char *name; int sky0[3], sky1[3], fog[3], road[3], walkA[3], walkB[3], grass[3], water[3], lane[3]; float fogk; } LookDef;
/* sunset over the Bluegrass: warm sky, cool asphalt, additive tail lights in mind */
static const LookDef LOOK = {
    "NEON DUSK", { 5, 7, 19 }, { 31, 15, 8 }, { 24, 14, 9 }, { 9, 9, 11 }, { 16, 15, 14 }, { 14, 13, 12 }, { 10, 16, 7 }, { 5, 11, 19 }, { 31, 25, 6 }, 0.0135f
};

/* ---- HUD / rules ---- */
#define JOB_BONUS 500
#define KILL_SCORE 100
#define MARKER_PICKUP 2.6f
#define MARKER_DROP 3.2f
#define RESCUE_TIME 2.0f       /* seconds stopped in the drop zone with the crew before it counts */
#endif
