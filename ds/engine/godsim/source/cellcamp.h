// cellcamp.h - COSMOS KEEPER Stage I: CELL, the campaign DATA (levels, story, part unlocks).
// Pure data, no code. Edit this file to rebuild the world: every number below is a knob the game reads.
//   gm      goal as a percent of the CELL section goal (24 mutation points in the default project). 0 = boss level.
//   plants  algae on the board (level 1 uses the project's CELL section value instead)
//   prey    small drifters that flee (level 1 uses the project's value)
//   preds   hunters that chase you      phpt  hit points of each hunter
//   cur     current strength 0..2 (pushes the cell, alternating direction by water band)
//   nvent   toxic vents (positions vx/vy), the algae grows thick around them
//   nkelp   kelp patches (positions kx/ky): a cell inside a patch cannot be tracked by hunters
//   boss    1 = the level ends when the Leviathan dies
//   bg_a/bg_b  water colour top / bottom (r,g,b 0..31)
// Text lines are at most 30 characters (the top screen is 32 characters wide) and end with a NULL.
#pragma once
#include <stdint.h>
#include <string.h>

#define NLEV 6

typedef struct {
    const char *name;
    int gm, plants, prey, preds, phpt, cur, nvent, nkelp, boss;
    int bg_a[3], bg_b[3];
    int vx[4], vy[4], kx[4], ky[4];
    const char *intro[8];
    const char *outro[8];
} CellLevel;

static const char *const CELL_PROLOGUE[] = {
    "COSMOS KEEPER", "STAGE I: CELL", "",
    "FOUR BILLION YEARS AGO THE",
    "EARTH WAS NEW AND SO WAS LIFE.",
    "IN A WARM TIDE POOL, ONE TINY",
    "CELL BEGAN TO SWIM.",
    "THAT CELL IS YOU.", 0
};

static const char *const CELL_ENDING[] = {
    "THE LEVIATHAN SINKS INTO THE",
    "DARK. THE SEA IS YOURS.",
    "",
    "YOUR CHILDREN WILL GROW LEGS,",
    "EYES AND, ONE DAY, MINDS.",
    "",
    "STAGE I COMPLETE",
    "NEXT: STAGE II  CREATURE", 0
};

// Part order matches CELL_PARTS in cell.c: flagellum cilia filter jaw shell spikes eyespot antenna toxin shock frill
// The number is the level (1..6) from which the part can be built (0 = from the start).
static const int CELL_UNLOCK[11] = { 0, 0, 0, 0, 1, 2, 1, 2, 3, 4, 0 };

static const CellLevel CELL_LEVELS[NLEV] = {
    {   "TIDE POOL", 200, 0, 0, 1, 2, 0, 0, 0, 0,
        { 2, 8, 16 }, { 1, 4, 10 }, { 0 }, { 0 }, { 0 }, { 0 },
        { "LEVEL 1  THE TIDE POOL", "",
          "A WARM POOL ON A YOUNG EARTH.", "EAT ALGAE. HUNT THE DRIFTERS.",
          "TOUCH TO SWIM. B TO STING.", "START OPENS THE WORKSHOP.", 0 },
        { "THE POOL HOLDS YOUR KIND NOW.", "BUT THE TIDE IS RISING AND",
          "SOMETHING HUNGRY CAME WITH IT.", "",
          "NEW PARTS: SHELL, EYESPOT", 0 } },
    {   "REEF SHALLOWS", 260, 14, 6, 2, 3, 1, 0, 0, 0,
        { 2, 12, 17 }, { 1, 6, 12 }, { 0 }, { 0 }, { 0 }, { 0 },
        { "LEVEL 2  REEF SHALLOWS", "",
          "THE TIDE CARRIED YOU OUT TO", "THE REEF. CURRENTS PUSH YOU",
          "SIDEWAYS AND HUNTERS PATROL.", "A SHELL BLUNTS THEIR BITE.", 0 },
        { "YOU OUTLASTED THE PATROLS.", "BEYOND THE REEF THE KELP",
          "GROWS TALL AND DARK.", "",
          "NEW PARTS: ANTENNA, SPIKES", 0 } },
    {   "KELP FOREST", 320, 16, 7, 3, 3, 1, 0, 4, 0,
        { 3, 13, 9 }, { 1, 7, 6 }, { 0 }, { 0 }, { 50, 120, 190, 215 }, { 80, 140, 60, 120 },
        { "LEVEL 3  KELP FOREST", "",
          "HIDE IN THE KELP AND HUNTERS", "LOSE YOUR SCENT. WAIT FOR",
          "THEM TO DRIFT AWAY, THEN", "STRIKE FIRST.", 0 },
        { "THE KELP KEEPS YOUR SECRET.", "NOW THE FLOOR DROPS AWAY",
          "INTO THE OPEN SEA.", "",
          "NEW PART: TOXIN", 0 } },
    {   "OPEN SEA", 380, 12, 6, 4, 4, 2, 0, 0, 0,
        { 1, 6, 18 }, { 0, 2, 9 }, { 0 }, { 0 }, { 0 }, { 0 },
        { "LEVEL 4  THE OPEN SEA", "",
          "NOWHERE TO HIDE. STRONG", "CURRENTS AND FOUR HUNTERS.",
          "TOXIN LETS YOU FIGHT BACK", "FROM A DISTANCE.", 0 },
        { "YOU RULE THE OPEN WATER.", "BUT HEAT SHIMMERS FAR BELOW.",
          "SOMETHING BURNS IN THE DARK.", "",
          "NEW PART: SHOCK", 0 } },
    {   "DEEP VENTS", 440, 12, 5, 3, 4, 0, 4, 0, 0,
        { 6, 2, 3 }, { 3, 1, 2 }, { 40, 120, 200, 120 }, { 70, 120, 80, 150 }, { 0 }, { 0 },
        { "LEVEL 5  DEEP VENTS", "",
          "HOT TOXIC PLUMES POUR FROM", "THE SEABED. THEY BURN, BUT",
          "ALGAE GROWS THICK AROUND", "THEM. STAY OUT OF THE RED.", 0 },
        { "YOU LIVE WHERE NOTHING SHOULD.", "FROM THE ABYSS COMES A",
          "HUGE SHADOW. THE LEVIATHAN", "HAS WOKEN.",
          "", "BUILD A WEAPON FIRST.", 0 } },
    {   "THE ABYSS", 0, 10, 4, 2, 3, 0, 2, 0, 1,
        { 1, 1, 6 }, { 0, 0, 2 }, { 70, 190, 0, 0 }, { 80, 140, 0, 0 }, { 0 }, { 0 },
        { "LEVEL 6  THE ABYSS", "",
          "THE LEVIATHAN CELL, OLD GIANT", "OF THE DEEP. IT HUNTS ALL.",
          "STAY FAR. STING. RETREAT.", "TOXIN OR SHOCK IS A MUST.", 0 },
        { 0 } },
};

/* ---- the CLVL data-block section: the editor can replace every level below without touching C ----------------------
 * Layout (all little-endian, 3076 bytes): byte 0 version (1), byte 1 level count (6), bytes 2-3 reserved, then six records of 512:
 *   0-1 gm  2 plants  3 prey  4 preds  5 phpt  6 cur  7 nvent  8 nkelp  9 boss  10-12 bg_a rgb  13-15 bg_b rgb
 *   16-19 vx  20-23 vy  24-27 kx  28-31 ky  (one byte each: x 0..255, y 0..191)
 *   32-47 name (16 bytes, NUL padded)  48 intro line count (0..7)  49 outro line count (0..7)
 *   50..  intro lines then outro lines, 7 + 7 slots of 31 bytes (30 characters + NUL)
 * The engine starts from the static table above and overlays this section when the ROM carries one; anything out of range is
 * clamped, so a damaged or hand-edited section can never overrun an engine array. */
#define CLVL_REC 512
#define CLVL_SIZE (4 + NLEV * CLVL_REC)
static char CELL_TXT[NLEV][2][7][31];
static char CELL_NAMES[NLEV][17];
static CellLevel CELL_RT[NLEV];
static void cellcamp_init(void) { memcpy(CELL_RT, CELL_LEVELS, sizeof CELL_RT); }
static int cc_clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static int cellcamp_unpack(const uint8_t *in, int len)
{
    int i, k, j;
    if (!in || len < CLVL_SIZE || in[0] != 1 || in[1] != NLEV) return -1;
    for (i = 0; i < NLEV; i++)
    {
        const uint8_t *r = in + 4 + i * CLVL_REC; CellLevel *L = &CELL_RT[i];
        L->gm = r[0] | (r[1] << 8); if (L->gm > 2000) L->gm = 2000;
        L->plants = cc_clamp(r[2], 1, 24); L->prey = cc_clamp(r[3], 0, 8); L->preds = cc_clamp(r[4], 0, 6); L->phpt = cc_clamp(r[5], 1, 20);
        L->cur = cc_clamp(r[6], 0, 2); L->nvent = cc_clamp(r[7], 0, 4); L->nkelp = cc_clamp(r[8], 0, 4); L->boss = r[9] ? 1 : 0;
        for (k = 0; k < 3; k++) { L->bg_a[k] = cc_clamp(r[10 + k], 0, 28); L->bg_b[k] = cc_clamp(r[13 + k], 0, 28); }
        for (k = 0; k < 4; k++) { L->vx[k] = cc_clamp(r[16 + k], 20, 236); L->vy[k] = cc_clamp(r[20 + k], 52, 156); L->kx[k] = cc_clamp(r[24 + k], 24, 232); L->ky[k] = cc_clamp(r[28 + k], 62, 142); }
        for (k = 0; k < 16; k++) { char c = (char)r[32 + k]; if (c >= 'a' && c <= 'z') c = (char)(c - 32); CELL_NAMES[i][k] = (c >= 32 && c < 127) ? c : 0; }
        CELL_NAMES[i][16] = 0; if (!CELL_NAMES[i][0]) strcpy(CELL_NAMES[i], "LEVEL"); L->name = CELL_NAMES[i];
        for (k = 0; k < 2; k++)
        {
            int n = cc_clamp(r[48 + k], 0, 7);
            for (j = 0; j < 7; j++)
            {
                const uint8_t *src = r + 50 + (k * 7 + j) * 31; char *d = CELL_TXT[i][k][j]; int q, w = 0;
                for (q = 0; q < 30 && src[q]; q++) { char c = (char)src[q]; if (c >= 'a' && c <= 'z') c = (char)(c - 32); if (c >= 32 && c < 127) d[w++] = c; }
                d[w] = 0;
                if (k == 0) L->intro[j] = j < n ? d : 0; else L->outro[j] = j < n ? d : 0;
            }
            if (k == 0) L->intro[7] = 0; else L->outro[7] = 0;
        }
        if (i != NLEV - 1) L->boss = 0;           /* only the last level can be the boss level */
        else L->boss = 1;
        if (!L->boss && L->gm == 0) L->gm = 100;
        if (L->boss) L->gm = 0;
    }
    return 0;
}
