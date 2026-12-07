/* cell.c - see cell.h. No DS headers: this compiles and is tested on the host. */
#include "cell.h"
#include <string.h>

/* Same order and numbers as kit/nrcell.js. speed/turn/armor/plant/meat are x100. */
const CellPartDef CELL_PARTS[] = {
    /* id          slot               cost speed turn sense armor thorns toxin shock plant meat bite reach */
    { "flagellum", CELL_SLOT_MOVE,   1,  55,   0,   0,    0,    0,    0,    0,    0,   0,   0,   0 },
    { "cilia",     CELL_SLOT_MOVE,   1,  25,  30,   0,    0,    0,    0,    0,    0,   0,   0,   0 },
    { "filter",    CELL_SLOT_MOUTH,  1,   0,   0,   0,    0,    0,    0,    0,   50,   0,   0,   2 },
    { "jaw",       CELL_SLOT_MOUTH,  2,   0,   0,   0,    0,    0,    0,    0,    0,  50,   1,   0 },
    { "shell",     CELL_SLOT_ARMOR,  2, -20,   0,   0,   60,    0,    0,    0,    0,   0,   0,   0 },
    { "spikes",    CELL_SLOT_ARMOR,  2,   0,   0,   0,    0,    1,    0,    0,    0,   0,   0,   0 },
    { "eyespot",   CELL_SLOT_SENSE,  1,   0,   0,  34,    0,    0,    0,    0,    0,   0,   0,   0 },
    { "antenna",   CELL_SLOT_SENSE,  1,   0,  15,  50,    0,    0,    0,    0,    0,   0,   0,   0 },
    { "toxin",     CELL_SLOT_WEAPON, 2,   0,   0,   0,    0,    0,    1,    0,    0,   0,   0,   0 },
    { "shock",     CELL_SLOT_WEAPON, 3,   0,   0,   0,    0,    0,    0,    1,    0,   0,   0,   0 },
    { "frill",     CELL_SLOT_DECOR,  0,   0,   0,   0,    0,    0,    0,    0,    0,   0,   0,   0 }
};
const int CELL_PART_COUNT = sizeof(CELL_PARTS) / sizeof(CELL_PARTS[0]);

/* kit/nrcell.js PALETTE, same order: PALE, ACID, TOXIC, BRUISE, RUST, CYAN, INK, BLOOD. */
const uint8_t CELL_COLORS[CELL_PALETTE][3] = {
    { 214, 232, 220 }, { 150, 240, 110 }, { 222, 236, 90 }, { 150, 96, 210 },
    { 214, 128, 78 }, { 96, 216, 226 }, { 28, 30, 44 }, { 206, 72, 84 }
};

int cell_part_index(const char *id) {
    int i;
    if (!id) return -1;
    for (i = 0; i < CELL_PART_COUNT; i++) if (!strcmp(id, CELL_PARTS[i].id)) return i;
    return -1;
}

void cell_build_default(CellBuild *b) {
    int i;
    if (!b) return;
    memset(b, 0, sizeof *b);
    for (i = 0; i < CELL_NAME - 1; i++) b->name[i] = 0;
    strncpy(b->name, "FIRST SPARK", CELL_NAME - 1);
    b->n = 2; b->id[0] = (uint8_t)cell_part_index("flagellum"); b->id[1] = (uint8_t)cell_part_index("filter");
    b->color = 0; b->pattern = 0;
}

int cell_build_valid(const CellBuild *b) {
    int i;
    if (!b) return CELL_ERR_PARTS;
    if (!b->name[0]) return CELL_ERR_NAME;
    if (b->n < 1 || b->n > CELL_MAX_PARTS) return CELL_ERR_PARTS;
    for (i = 0; i < b->n; i++) if (b->id[i] >= CELL_PART_COUNT) return CELL_ERR_PART_ID;
    if (b->color >= CELL_PALETTE) return CELL_ERR_COLOR;
    if (b->pattern >= CELL_PATTERNS) return CELL_ERR_PATTERN;
    return CELL_OK;
}

void cell_build_normalise(CellBuild *b) {
    int i;
    if (!b) return;
    if (b->n > CELL_MAX_PARTS) b->n = CELL_MAX_PARTS;
    for (i = 0; i < CELL_NAME; i++) if (!b->name[i]) break;
    b->name[CELL_NAME - 1] = 0;
    if (!b->name[0]) strncpy(b->name, "UNNAMED", CELL_NAME - 1);
    if (b->color >= CELL_PALETTE) b->color = 0;
    if (b->pattern >= CELL_PATTERNS) b->pattern = 0;
    for (i = 0; i < b->n; i++) if (b->id[i] >= CELL_PART_COUNT) b->id[i] = (uint8_t)cell_part_index("frill");
}

int cell_build_add(CellBuild *b, int part) {
    if (!b || part < 0 || part >= CELL_PART_COUNT || b->n >= CELL_MAX_PARTS) return 0;
    b->id[b->n++] = (uint8_t)part;
    return 1;
}

void cell_build_remove(CellBuild *b, int part) {
    int i;
    if (!b || part < 0 || part >= CELL_PART_COUNT) return;
    for (i = b->n - 1; i >= 0; i--) if (b->id[i] == part) {
        memmove(&b->id[i], &b->id[i + 1], (size_t)(b->n - i - 1));
        b->n--;
        return;
    }
}

int cell_build_has(const CellBuild *b, int part) {
    int i;
    if (!b) return 0;
    for (i = 0; i < b->n; i++) if (b->id[i] == part) return 1;
    return 0;
}

void cell_stats(const CellBuild *b, CellStats *st) {
    int i;
    if (!st) return;
    memset(st, 0, sizeof *st);
    st->speed = 90; st->turn = 10; st->sense = 20; st->plant = 15; st->meat = 10; st->reach = 6;
    if (!b) return;
    for (i = 0; i < b->n && i < CELL_MAX_PARTS; i++) {
        const CellPartDef *p;
        if (b->id[i] >= CELL_PART_COUNT) continue;
        p = &CELL_PARTS[b->id[i]];
        st->parts++; st->complexity += p->cost;
        st->speed += p->speed; st->turn += p->turn; st->sense += p->sense; st->armor += p->armor;
        st->thorns += p->thorns; st->toxin += p->toxin; st->shock += p->shock;
        st->plant += p->plant; st->meat += p->meat; st->bite += p->bite; st->reach += p->reach;
    }
    if (st->speed < 40) st->speed = 40;
    if (st->speed > 260) st->speed = 260;
    if (st->turn < 4) st->turn = 4;
    if (st->turn > 90) st->turn = 90;
    if (st->sense < 12) st->sense = 12;
    if (st->sense > 120) st->sense = 120;
    if (st->armor < 0) st->armor = 0;
    if (st->armor > 90) st->armor = 90;
    if (st->plant < 5) st->plant = 5;
    if (st->plant > 120) st->plant = 120;
    if (st->meat < 5) st->meat = 5;
    if (st->meat > 120) st->meat = 120;
}

int cell_diet(const CellStats *st) {
    if (!st) return CELL_DIET_MIXED;
    if (st->plant > st->meat * 125 / 100) return CELL_DIET_PLANT;
    if (st->meat > st->plant * 125 / 100) return CELL_DIET_MEAT;
    return CELL_DIET_MIXED;
}

int cell_radius_x10(int growth) {
    int r;
    if (growth < 0) growth = 0;
    /* 40 + 11 * sqrt(growth) would need a float; a fixed integer step is close enough and deterministic */
    r = 40 + growth / 3;
    return r > 100 ? 100 : r;
}

int cell_damage(const CellStats *st, int incoming) {
    int armor = st ? st->armor : 0, d;
    if (incoming < 0) incoming = 0;
    d = incoming * (100 - armor) / 100;
    return d < 2 ? 2 : d;
}

int cell_fire_cooldown(const CellStats *st) {
    if (!st) return 0;
    if (st->toxin) return 90;
    if (st->shock) return 150;
    return 0;
}

int cell_mutation_gain(int kind) {
    if (kind == CELL_GAIN_PREY) return 6;
    if (kind == CELL_GAIN_PREDATOR) return 4;
    return 1;
}

/* ---- the three Stage I modes (kit/nrcell.js MODES, same names and numbers) ---- */
const char *cell_mode_name(int mode) {
    switch (mode) {
    case CELL_MODE_HUMANOID: return "HUMANOID";
    case CELL_MODE_NUDIBRANCH: return "NUDIBRANCH";
    default: return "CELL";
    }
}
int cell_mode_valid(int mode) { return mode >= 0 && mode < CELL_MODE_COUNT; }

uint16_t cell_body_ability(int body) {
    switch (body) {
    case CELL_BODY_FISH: return CELL_AB_FAST;
    case CELL_BODY_CRAB: return CELL_AB_ARMOUR;
    case CELL_BODY_STARFISH: return CELL_AB_REGEN;
    case CELL_BODY_URCHIN: return CELL_AB_THORNS;
    case CELL_BODY_JELLY: return CELL_AB_SHOCK;
    case CELL_BODY_GIANT: return CELL_AB_GIANT;
    default: return 0;
    }
}
const char *cell_body_name(int body) {
    switch (body) {
    case CELL_BODY_FISH: return "FISH";
    case CELL_BODY_CRAB: return "CRAB";
    case CELL_BODY_STARFISH: return "STARFISH";
    case CELL_BODY_URCHIN: return "URCHIN";
    case CELL_BODY_JELLY: return "JELLY";
    case CELL_BODY_GIANT: return "GIANT";
    default: return "BODY";
    }
}

void cell_abilities_apply(CellStats *st, uint16_t abilities) {
    if (!st) return;
    if (abilities & CELL_AB_FAST) st->speed += 24;
    if (abilities & CELL_AB_ARMOUR) st->armor += 18;
    if (abilities & CELL_AB_THORNS) st->thorns = 1;
    if (abilities & CELL_AB_SHOCK) st->shock = 1;
    if (abilities & CELL_AB_SENSE) st->sense += 8;
    if (st->speed > 260) st->speed = 260;
    if (st->armor > 90) st->armor = 90;
    if (st->sense > 120) st->sense = 120;
}

int cell_radius_mode_x10(int growth, int mode, uint16_t abilities) {
    int r;
    if (growth < 0) growth = 0;
    if (mode == CELL_MODE_NUDIBRANCH) {
        r = 40 + growth / 2;                       /* the reef's bodies grow far past a cell's cap */
        if (abilities & CELL_AB_GIANT) r += r / 4;
        return r > 260 ? 260 : r;
    }
    r = cell_radius_x10(growth);
    if (abilities & CELL_AB_GIANT) r += r / 4;
    return r > 140 ? 140 : r;
}

int cell_photosynthesis(uint16_t abilities) { return (abilities & CELL_AB_PLANT) ? 6 : 0; }
int cell_regeneration(uint16_t abilities) { return (abilities & CELL_AB_REGEN) ? 1 : 0; }

int cell_humanoid_next(int phase, int womb_eaten, int creature_eaten, int goal) {
    if (phase == CELL_HUMANOID_WOMB && womb_eaten >= CELL_WOMB_GOAL) return CELL_HUMANOID_CREATURE;
    if (phase == CELL_HUMANOID_CREATURE && goal > 0 && creature_eaten >= goal) return CELL_HUMANOID_DONE;
    return -1;
}

uint32_t cell_checksum(const CellBuild *b) {
    uint32_t h = 2166136261u;
    int i;
    if (!b) return h;
    h = (h ^ b->n) * 16777619u;
    for (i = 0; i < b->n; i++) h = (h ^ b->id[i]) * 16777619u;
    h = (h ^ b->color) * 16777619u;
    h = (h ^ b->pattern) * 16777619u;
    for (i = 0; i < CELL_NAME; i++) h = (h ^ (uint8_t)b->name[i]) * 16777619u;
    return h;
}

int cell_pack(const CellConfig *cfg, uint8_t *out, int cap) {
    int i;
    if (!cfg || !out || cap < CELL_SECTION_SIZE) return -1;
    memset(out, 0, CELL_SECTION_SIZE);
    out[0] = 1;
    out[1] = cfg->build.n;
    out[2] = cfg->build.color;
    out[3] = cfg->build.pattern;
    out[4] = (uint8_t)(cfg->goal & 255); out[5] = (uint8_t)(cfg->goal >> 8);
    out[6] = (uint8_t)(cfg->canEvolveAt & 255); out[7] = (uint8_t)(cfg->canEvolveAt >> 8);
    out[8] = cfg->plants; out[9] = cfg->prey; out[10] = cfg->predators; out[11] = cfg->drain;
    for (i = 0; i < cfg->build.n && i < CELL_MAX_PARTS; i++) out[12 + i] = cfg->build.id[i];
    for (i = 0; i < CELL_NAME - 1; i++) out[20 + i] = (uint8_t)cfg->build.name[i];
    out[35] = cell_mode_valid(cfg->mode) ? cfg->mode : CELL_MODE_CELL;
    return CELL_SECTION_SIZE;
}

int cell_unpack(CellConfig *cfg, const uint8_t *in, int len) {
    int i;
    if (!cfg || !in || len < CELL_SECTION_SIZE || in[0] != 1) return -1;
    memset(cfg, 0, sizeof *cfg);
    cfg->build.n = in[1] > CELL_MAX_PARTS ? CELL_MAX_PARTS : in[1];
    cfg->build.color = in[2]; cfg->build.pattern = in[3];
    cfg->mode = in[35] < CELL_MODE_COUNT ? in[35] : CELL_MODE_CELL;
    cfg->goal = (uint16_t)(in[4] | in[5] << 8);
    cfg->canEvolveAt = (uint16_t)(in[6] | in[7] << 8);
    cfg->plants = in[8]; cfg->prey = in[9]; cfg->predators = in[10]; cfg->drain = in[11];
    for (i = 0; i < cfg->build.n; i++) cfg->build.id[i] = in[12 + i] >= CELL_PART_COUNT ? (uint8_t)cell_part_index("frill") : in[12 + i];
    for (i = 0; i < CELL_NAME - 1; i++) cfg->build.name[i] = (char)in[20 + i];
    cfg->build.name[CELL_NAME - 1] = 0;
    cell_build_normalise(&cfg->build);
    if (cfg->goal == 0) cfg->goal = 24;
    if (cfg->canEvolveAt == 0 || cfg->canEvolveAt > cfg->goal) cfg->canEvolveAt = (uint16_t)(cfg->goal / 2);
    if (!cfg->plants) cfg->plants = 14;
    if (!cfg->prey) cfg->prey = 5;
    if (!cfg->predators) cfg->predators = 3;
    if (!cfg->drain) cfg->drain = 6;
    return CELL_OK;
}

int cell_save_record(uint8_t out[CELL_SAVE_SIZE], const CellBuild *b, uint16_t mutations) {
    uint32_t sum;
    int i;
    if (!out || !b || cell_build_valid(b) != CELL_OK) return 0;
    memset(out, 0, CELL_SAVE_SIZE);
    out[0] = 1; out[1] = 2;                     /* version 2: build + mutations */
    out[2] = b->n; out[3] = b->color; out[4] = b->pattern;
    out[5] = (uint8_t)(mutations & 255); out[6] = (uint8_t)(mutations >> 8);
    for (i = 0; i < b->n; i++) out[8 + i] = b->id[i];
    for (i = 0; i < CELL_NAME - 1; i++) out[16 + i] = (uint8_t)b->name[i];
    sum = cell_checksum(b);
    out[CELL_SAVE_SIZE - 4] = (uint8_t)(sum & 255); out[CELL_SAVE_SIZE - 3] = (uint8_t)((sum >> 8) & 255);
    out[CELL_SAVE_SIZE - 2] = (uint8_t)((sum >> 16) & 255); out[CELL_SAVE_SIZE - 1] = (uint8_t)((sum >> 24) & 255);
    return 1;
}

int cell_load_record(const uint8_t in[CELL_SAVE_SIZE], CellBuild *b, uint16_t *mutations) {
    uint32_t sum, want;
    CellBuild t;
    int i;
    if (!in || !b || !mutations || in[0] != 1 || in[1] != 2) return 0;
    memset(&t, 0, sizeof t);
    t.n = in[2]; t.color = in[3]; t.pattern = in[4];
    for (i = 0; i < t.n && i < CELL_MAX_PARTS; i++) t.id[i] = in[8 + i];
    for (i = 0; i < CELL_NAME - 1; i++) t.name[i] = (char)in[16 + i];
    t.name[CELL_NAME - 1] = 0;
    if (cell_build_valid(&t) != CELL_OK) return 0;
    want = (uint32_t)in[44] | (uint32_t)in[45] << 8 | (uint32_t)in[46] << 16 | (uint32_t)in[47] << 24;
    sum = cell_checksum(&t);
    if (sum != want) return 0;                  /* a build from another project, or a damaged save */
    *b = t;
    *mutations = (uint16_t)(in[5] | in[6] << 8);
    return 1;
}
