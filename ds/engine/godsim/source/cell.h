/* cell.h - COSMOS KEEPER Stage I (CELL) rules for the DS god-sim engine.
 *
 * Same split as the arcade power-ups and the world3d inventory: the parts table, the stats, the diet, the
 * damage and the save record live in portable C with no DS headers, so ds/tests/test_cell_c.c can compile
 * and prove them here. main.c only draws, reads the stylus and calls these. main.c itself is source only
 * (no BlocksDS toolchain on this machine).
 *
 * Fixed point: speed, turn, armour, plant and meat are stored x100 (so 0.65 is 65) to keep the DS off
 * floating point. PART IDs are the same strings the kit uses (kit/nrcell.js), in the same order.
 */
#pragma once
#include <stdint.h>

#define CELL_MAX_PARTS 8
#define CELL_NAME 16
#define CELL_PALETTE 8
#define CELL_PATTERNS 4
#define CELL_SECTION_SIZE 48
#define CELL_SAVE_SIZE 48

/* Stage I has three life modes, chosen in the editor and packed in the CELL section's byte 35. */
enum { CELL_MODE_CELL, CELL_MODE_HUMANOID, CELL_MODE_NUDIBRANCH, CELL_MODE_COUNT };
/* Humanoid phases, and the counters that move between them (see cell_humanoid_next). */
enum { CELL_HUMANOID_SPERM, CELL_HUMANOID_WOMB, CELL_HUMANOID_CREATURE, CELL_HUMANOID_DONE };
#define CELL_WOMB_GOAL 5
/* Abilities kept from a meal: one bit each. */
enum { CELL_AB_PLANT = 1, CELL_AB_FAST = 2, CELL_AB_ARMOUR = 4, CELL_AB_THORNS = 8,
       CELL_AB_SHOCK = 16, CELL_AB_REGEN = 32, CELL_AB_GIANT = 64, CELL_AB_SENSE = 128 };
/* The six bodies a nudibranch can eat (same kinds as kit/nrcell.js preyType). */
enum { CELL_BODY_FISH, CELL_BODY_CRAB, CELL_BODY_STARFISH, CELL_BODY_URCHIN, CELL_BODY_JELLY, CELL_BODY_GIANT, CELL_BODY_COUNT };

enum { CELL_SLOT_MOVE, CELL_SLOT_MOUTH, CELL_SLOT_ARMOR, CELL_SLOT_SENSE, CELL_SLOT_WEAPON, CELL_SLOT_DECOR };
enum { CELL_DIET_PLANT, CELL_DIET_MEAT, CELL_DIET_MIXED };
enum { CELL_GAIN_PLANT, CELL_GAIN_PREY, CELL_GAIN_PREDATOR };
/* cell_build_valid results */
enum { CELL_OK, CELL_ERR_NAME, CELL_ERR_PARTS, CELL_ERR_PART_ID, CELL_ERR_COLOR, CELL_ERR_PATTERN };

typedef struct {
    const char *id;
    uint8_t slot, cost;
    int8_t speed, turn, sense, armor, thorns, toxin, shock, plant, meat, bite, reach;   /* x100 for speed/turn/armor/plant/meat */
} CellPartDef;

typedef struct { uint8_t n, id[CELL_MAX_PARTS], color, pattern; char name[CELL_NAME]; } CellBuild;

typedef struct {
    int speed, turn, sense, armor, thorns, toxin, shock, plant, meat, bite, reach, complexity, parts;   /* x100 where noted */
} CellStats;

typedef struct {
    uint16_t goal, canEvolveAt;
    uint8_t plants, prey, predators, drain;    /* drain is x100 per frame (6 = 0.06) */
    CellBuild build;
    uint8_t mode;                              /* CELL_MODE_* */
} CellConfig;

extern const CellPartDef CELL_PARTS[];
extern const int CELL_PART_COUNT;
/* The eight palette colours, RGB888, in kit/nrcell.js order (used when the cell walks out as a creature). */
extern const uint8_t CELL_COLORS[CELL_PALETTE][3];

void cell_build_default(CellBuild *b);
int  cell_part_index(const char *id);                 /* -1 when there is no such part */
int  cell_build_valid(const CellBuild *b);            /* CELL_OK or a CELL_ERR_* code */
void cell_build_normalise(CellBuild *b);              /* clamp to what the engine can draw/use */
int  cell_build_add(CellBuild *b, int part);          /* returns 1 when added, 0 when full/unknown */
void cell_build_remove(CellBuild *b, int part);       /* removes the last one of that part, 1 if it did */
int  cell_build_has(const CellBuild *b, int part);    /* 1 = one or more */
void cell_stats(const CellBuild *b, CellStats *st);   /* aggregated and capped */
int  cell_diet(const CellStats *st);                  /* CELL_DIET_* */
int  cell_radius_x10(int growth);                     /* 40..100, the drawn/hit radius x10 */

/* ---- the three Stage I modes ---- */
const char *cell_mode_name(int mode);                 /* "CELL" / "HUMANOID" / "NUDIBRANCH" */
int  cell_mode_valid(int mode);
uint16_t cell_body_ability(int body);                 /* CELL_BODY_* -> CELL_AB_* bit (0 = unknown) */
const char *cell_body_name(int body);                 /* "FISH", "CRAB", ... */
void cell_abilities_apply(CellStats *st, uint16_t abilities);   /* nudibranch/sperm meals, re-capped */
int  cell_radius_mode_x10(int growth, int mode, uint16_t abilities);
int  cell_photosynthesis(uint16_t abilities);         /* energy x100 gained per frame */
int  cell_regeneration(uint16_t abilities);           /* health gained every 14th frame */
int  cell_humanoid_next(int phase, int womb_eaten, int creature_eaten, int goal);  /* -1 = no change */
int  cell_damage(const CellStats *st, int incoming);  /* armour applied, never below 2 */
int  cell_fire_cooldown(const CellStats *st);         /* 0 = no weapon, else 90 (toxin) / 150 (shock) */
int  cell_mutation_gain(int kind);                    /* CELL_GAIN_* -> 1 / 6 / 4 */
uint32_t cell_checksum(const CellBuild *b);

/* CELL section in the NRGDATA1 block (48 bytes) */
int  cell_pack(const CellConfig *cfg, uint8_t *out, int cap);      /* bytes written, or -1 when cap is short */
int  cell_unpack(CellConfig *cfg, const uint8_t *in, int len);     /* CELL_OK, or -1 for a bad section */
/* compact save: build + mutation points + checksum. A record from another build or a damaged one is refused. */
int  cell_save_record(uint8_t out[CELL_SAVE_SIZE], const CellBuild *b, uint16_t mutations);
int  cell_load_record(const uint8_t in[CELL_SAVE_SIZE], CellBuild *b, uint16_t *mutations);   /* 1 = loaded, 0 = refused */
