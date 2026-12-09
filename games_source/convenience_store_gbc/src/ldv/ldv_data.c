/* Last Daydream V: data tables.
 * Everything here is const ROM data read through BANKED accessors, so the tables can live in their own
 * cartridge bank.  Maps, warps, chests, npcs and bosses come from tools/ldv_maps.py (ldv_maps.inc). */

#pragma bank 255

#include <stdint.h>
#include <string.h>

#include "ldv/ldv_data.h"
#include "ldv/ldv_defs.h"

/* ---- jobs: name, hp0, hp/level, base str agl int vit, gain/level in quarters, caster ---- */
static const ldv_job_t jobs[N_JOBS] = {
    {"FIGHTER", 38, 15, {10, 6, 2, 9}, {6, 3, 1, 5}, C_NONE},
    {"THIEF", 28, 11, {6, 12, 4, 6}, {3, 6, 2, 3}, C_NONE},
    {"MONK", 34, 14, {11, 8, 2, 11}, {6, 4, 1, 6}, C_NONE},
    {"RED MAGE", 26, 10, {7, 8, 9, 5}, {4, 4, 4, 3}, C_RED},
    {"WHT MAGE", 24, 9, {4, 6, 11, 5}, {2, 3, 6, 3}, C_WHITE},
    {"BLK MAGE", 20, 8, {3, 6, 13, 3}, {1, 3, 7, 2}, C_BLACK},
};

/* ---- weapons: name, atk, hit, jobs, price ---- */
static const ldv_weapon_t weapons[N_WPN] = {
    {"FISTS", 0, 0, JM_M, 0},
    {"KNIFE", 5, 6, JM_F | JM_T | JM_R | JM_B, 30},
    {"SHORTSWD", 9, 4, JM_F | JM_T | JM_R, 100},
    {"RAPIER", 13, 8, JM_T | JM_R, 220},
    {"LONGSWD", 17, 3, JM_F | JM_R, 420},
    {"STAFF", 6, 2, JM_W | JM_B, 40},
    {"BATTLEAX", 23, 0, JM_F, 900},
    {"CLAW", 16, 6, JM_M, 600},
    {"FLAMESWD", 28, 6, JM_F | JM_R, 2400},
    {"HAMMER", 12, 2, JM_W, 260},
    {"MAGEROD", 14, 4, JM_B | JM_W | JM_R, 650},
    {"DREAMBLD", 40, 10, JM_F | JM_R | JM_T, 0},
};

/* ---- armor: name, def, jobs, price ---- */
static const ldv_armor_t armors[N_ARM] = {
    {"CLOTHES", 1, JM_ALL, 10},
    {"LEATHER", 4, JM_F | JM_T | JM_M | JM_R, 60},
    {"ROBE", 3, JM_W | JM_B | JM_R, 80},
    {"CHAINMAL", 9, JM_F | JM_T | JM_R, 250},
    {"GI", 6, JM_M | JM_T, 150},
    {"IRONARM", 14, JM_F, 700},
    {"SILKROBE", 8, JM_W | JM_B | JM_R, 500},
    {"STEELMAL", 20, JM_F, 1500},
    {"DRAGONGI", 18, JM_M | JM_T, 1800},
    {"STAGEGWN", 26, JM_ALL, 0},
};

/* ---- items: name, kind, power, price ---- */
static const ldv_item_t items[N_ITEMS] = {
    {"POTION", IK_HEAL, 60, 40},
    {"HI-POTN", IK_HEAL, 250, 250},
    {"ANTIDOTE", IK_CURE, 0, 30},
    {"REVIVE", IK_RAISE, 0, 400},
    {"TENT", IK_TENT, 0, 120},
    {"EXIT", IK_EXIT, 0, 200},
};

/* ---- spells: name, level, kind, power, element, target, class mask (bit per caster class), learn level ---- */
#define CM_W 2
#define CM_B 4
#define CM_R 8
static const ldv_spell_t spells[N_SPELLS] = {
    {"FIRE", 1, SK_DMG, 14, EL_FIRE, TG_FOE, CM_B | CM_R, 1},
    {"CURE", 1, SK_HEAL, 34, 0, TG_ALLY, CM_W | CM_R, 1},
    {"SLEEP", 1, SK_SLEEP, 0, 0, TG_ALLFOE, CM_B | CM_R, 3},
    {"FROST", 2, SK_DMG, 26, EL_ICE, TG_ALLFOE, CM_B | CM_R, 6},
    {"MEND", 2, SK_HEAL, 90, 0, TG_ALLY, CM_W, 6},
    {"PURE", 2, SK_CURE, 0, 0, TG_ALLY, CM_W | CM_R, 8},
    {"BOLT", 3, SK_DMG, 54, EL_BOLT, TG_FOE, CM_B | CM_R, 11},
    {"RAISE", 3, SK_RAISE, 0, 0, TG_ALLY, CM_W, 12},
    {"GRACE", 3, SK_HEALALL, 80, 0, TG_ALLALLY, CM_W, 15},
    {"HOLY", 3, SK_DMG, 62, EL_HOLY, TG_FOE, CM_W, 17},
};

/* ---- monsters ----
 * name, hp, atk, def, hit, agl, exp, gold, weak, resist, ai[4], fig, pal, flags
 * fig: 0..15 small figures, 16+ big boss figures (drawn at 2x). */
static const ldv_mon_t mons[N_MON] = {
    /*  0 */ {"SLIME", 9, 4, 0, 55, 2, 4, 8, EL_FIRE, 0, {E_ATTACK, E_ATTACK, E_ATTACK, E_POISON}, 0, 0, 0},
    /*  1 */ {"BAT", 7, 5, 0, 60, 20, 5, 6, 0, 0, {E_ATTACK, E_ATTACK, E_DOUBLE, E_ATTACK}, 1, 3, 0},
    /*  2 */ {"GOBLIN", 16, 7, 1, 60, 8, 9, 15, 0, 0, {E_ATTACK, E_ATTACK, E_ATTACK, E_DOUBLE}, 2, 3, 0},
    /*  3 */ {"WOLF", 22, 9, 1, 65, 16, 13, 16, 0, 0, {E_ATTACK, E_ATTACK, E_DOUBLE, E_ATTACK}, 3, 4, 0},
    /*  4 */ {"BLUE SLIME", 20, 8, 1, 60, 4, 11, 12, EL_FIRE, EL_ICE, {E_ATTACK, E_ATTACK, E_POISON, E_ATTACK}, 0, 1, 0},
    /*  5 */ {"MUSHROOM", 24, 9, 2, 60, 3, 15, 18, EL_FIRE, 0, {E_POISON, E_ATTACK, E_POISON, E_ATTACK}, 6, 2, 0},
    /*  6 */ {"SKELETON", 36, 13, 4, 65, 8, 26, 26, EL_HOLY | EL_FIRE, 0, {E_ATTACK, E_DOUBLE, E_ATTACK, E_ATTACK}, 4, 4, MF_UNDEAD},
    /*  7 */ {"EYE", 32, 11, 2, 65, 10, 28, 24, EL_BOLT, 0, {E_SLEEP, E_ATTACK, E_ATTACK, E_SLEEP}, 5, 5, 0},
    /*  8 */ {"CAVE BEAR", 62, 17, 5, 70, 8, 42, 36, 0, 0, {E_ATTACK, E_DOUBLE, E_CRUSH, E_ATTACK}, 8, 3, 0},
    /*  9 */ {"GHOST", 42, 14, 3, 65, 14, 40, 34, EL_HOLY, 0, {E_MUTE, E_ATTACK, E_ATTACK, E_MUTE}, 7, 6, MF_UNDEAD},
    /* 10 */ {"FROST BAT", 38, 16, 2, 70, 26, 46, 40, EL_FIRE, EL_ICE, {E_ATTACK, E_DOUBLE, E_ICE, E_ATTACK}, 1, 8, 0},
    /* 11 */ {"SNOW WOLF", 54, 19, 5, 70, 20, 54, 44, EL_FIRE, EL_ICE, {E_ATTACK, E_DOUBLE, E_ATTACK, E_CRUSH}, 3, 6, 0},
    /* 12 */ {"ICE GOLEM", 112, 23, 9, 70, 4, 92, 70, EL_FIRE | EL_BOLT, EL_ICE, {E_CRUSH, E_ATTACK, E_ICE, E_ATTACK}, 9, 8, 0},
    /* 13 */ {"IMP MAGE", 60, 21, 4, 70, 14, 78, 60, EL_ICE, EL_FIRE, {E_FIRE, E_ATTACK, E_FIRE, E_ICE}, 2, 5, 0},
    /* 14 */ {"KNIGHT", 124, 27, 14, 80, 10, 124, 92, EL_BOLT, 0, {E_ATTACK, E_DOUBLE, E_CRUSH, E_ATTACK}, 10, 4, 0},
    /* 15 */ {"SPECTER", 92, 25, 6, 70, 18, 112, 82, EL_HOLY, 0, {E_DRAIN, E_MUTE, E_ATTACK, E_DRAIN}, 7, 10, MF_UNDEAD},
    /* 16 */ {"DRONE", 72, 25, 8, 75, 22, 104, 90, EL_BOLT, 0, {E_BOLT, E_ATTACK, E_ATTACK, E_BOLT}, 12, 7, 0},
    /* 17 */ {"EXTRA", 104, 29, 8, 75, 16, 142, 112, 0, 0, {E_ATTACK, E_DOUBLE, E_SLEEP, E_ATTACK}, 11, 6, 0},
    /* 18 */ {"STAGEHAND", 196, 31, 16, 75, 6, 184, 140, EL_BOLT, 0, {E_CRUSH, E_DOUBLE, E_CRUSH, E_ATTACK}, 9, 10, 0},
    /* 19 */ {"RED SLIME", 42, 15, 3, 65, 5, 42, 40, EL_ICE, EL_FIRE, {E_FIRE, E_ATTACK, E_ATTACK, E_FIRE}, 0, 2, 0},
    /* 20 */ {"OGRE", 92, 23, 7, 72, 6, 82, 70, 0, 0, {E_ATTACK, E_CRUSH, E_ATTACK, E_DOUBLE}, 8, 9, 0},
    /* 21 */ {"WILD BOAR", 58, 18, 4, 70, 14, 52, 44, 0, 0, {E_ATTACK, E_ATTACK, E_CRUSH, E_ATTACK}, 3, 9, 0},
    /* 22 */ {"OLD GRIZZ", 250, 21, 6, 80, 9, 320, 400, EL_FIRE, 0, {E_ATTACK, E_CRUSH, E_DOUBLE, E_ATTACK}, 16, 3, MF_BOSS},
    /* 23 */ {"WARDEN", 430, 29, 14, 80, 6, 640, 800, EL_BOLT, 0, {E_CRUSH, E_ATTACK, E_DOUBLE, E_CRUSH}, 17, 4, MF_BOSS},
    /* 24 */ {"FROST WYRM", 620, 33, 10, 85, 16, 1150, 1500, EL_FIRE, EL_ICE, {E_ICE, E_ATTACK, E_ICE, E_CRUSH}, 18, 8, MF_BOSS},
    /* 25 */ {"HOLLOW KING", 900, 39, 16, 85, 14, 1950, 2500, EL_HOLY, 0, {E_ATTACK, E_BOLT, E_DOUBLE, E_DRAIN}, 19, 11, MF_BOSS | MF_UNDEAD},
    /* 26 */ {"DIRECTOR", 1600, 45, 18, 90, 18, 0, 0, EL_BOLT, 0, {E_CUT, E_BOLT, E_FIRE, E_DRAIN}, 20, 0, MF_BOSS},
};

/* ---- formations ---- */
#define NO 0xFF
static const ldv_form_t forms[N_FORM] = {
    /*  0 */ {{0, 0, NO, NO}, 0},        {{0, 0, 0, NO}, 0},          {{1, 1, NO, NO}, 0},
    /*  3 */ {{2, NO, NO, NO}, 0},       {{2, 2, NO, NO}, 0},         {{3, 0, NO, NO}, 0},
    /*  6 */ {{2, 3, NO, NO}, 0},        {{3, 3, NO, NO}, 0},         {{5, 5, NO, NO}, 0},
    /*  9 */ {{4, 4, 1, NO}, 0},         {{5, 2, 2, NO}, 0},          {{19, 19, NO, NO}, 0},
    /* 12 */ {{20, NO, NO, NO}, 0},      {{20, 2, NO, NO}, 0},        {{21, 21, 21, NO}, 0},
    /* 15 */ {{4, 4, 4, 4}, 0},          {{13, 2, NO, NO}, 0},        {{6, 6, NO, NO}, 0},
    /* 18 */ {{7, 7, NO, NO}, 0},        {{6, 7, NO, NO}, 0},         {{9, 6, NO, NO}, 0},
    /* 21 */ {{8, NO, NO, NO}, 0},       {{7, 7, 7, NO}, 0},          {{10, 10, 10, NO}, 0},
    /* 24 */ {{11, 11, NO, NO}, 0},      {{11, 10, 10, NO}, 0},       {{10, 10, 11, NO}, 0},
    /* 27 */ {{4, 4, 10, NO}, 0},        {{12, NO, NO, NO}, 0},       {{12, 10, 10, NO}, 0},
    /* 30 */ {{15, 15, NO, NO}, 0},      {{11, 11, 11, NO}, 0},       {{15, 9, NO, NO}, 0},
    /* 33 */ {{14, 14, NO, NO}, 0},      {{13, 13, 14, NO}, 0},       {{15, 15, 13, NO}, 0},
    /* 36 */ {{16, 16, 17, NO}, 0},      {{17, 17, NO, NO}, 0},       {{18, NO, NO, NO}, 0},
    /* 39 */ {{16, 16, 16, NO}, 0},
};

/* boss formations: appended after the table above in their own array (ids 40..44) */
static const ldv_form_t boss_forms[5] = {
    {{22, NO, NO, NO}, BF_NORUN}, {{23, NO, NO, NO}, BF_NORUN}, {{24, NO, NO, NO}, BF_NORUN},
    {{25, NO, NO, NO}, BF_NORUN}, {{26, NO, NO, NO}, BF_NORUN},
};

/* encounter pools per zone: six formation ids each */
static const uint8_t zone_pool[N_ZONES][6] = {
    {0, 1, 2, 3, 4, 5},          /* 0 plains near Dreamton */
    {6, 7, 8, 9, 10, 4},         /* 1 Whisperwood */
    {11, 12, 13, 14, 16, 15},    /* 2 eastern plains */
    {17, 18, 19, 20, 21, 22},    /* 3 Ember Cave */
    {23, 24, 25, 26, 27, 28},    /* 4 snowfields */
    {29, 30, 31, 32, 33, 30},    /* 5 Frost Crypt */
    {33, 34, 35, 36, 33, 35},    /* 6 Hollow Castle and its lands */
    {36, 37, 38, 39, 37, 38},    /* 7 The Set */
};

/* experience needed to reach level n (index n-1) */
static const uint16_t exp_table[LDV_MAX_LV] = {
    0, 16, 40, 80, 140, 220, 330, 470, 650, 880, 1170, 1520, 1940, 2440, 3030, 3730, 4540, 5480, 6560, 7800,
};

/* shops: six per kind, 0xFF ends the list.  index = (map - 1) * 3 + (tile - M_SHOPI). kind 0 items, 1 weapons, 2 armor */
static const uint8_t shop_list[6][7] = {
    {I_POTION, I_ANTIDOTE, I_TENT, I_EXIT, NO, NO, NO},
    {1, 2, 5, 9, 7, NO, NO},
    {0, 1, 2, 4, 3, NO, NO},
    {I_POTION, I_HIPOT, I_ANTIDOTE, I_REVIVE, I_TENT, I_EXIT, NO},
    {4, 3, 10, 6, 7, NO, NO},
    {6, 5, 3, 4, 8, NO, NO},
};

/* ---- story text: lines separated by '|', at most 4 lines of 18 characters ---- */
static const char *const texts[] = {
    /*  0 */ "THE CITY SLEEPS.|BUT ONE DREAM STAYS|ON AIR. FOUR ORBS|KEEP IT RUNNING.",
    /*  1 */ "A DIRECTOR HIDES|BEHIND THE SET.|FIND THE ORBS.|BREAK THE SHOW.",
    /*  2 */ "FOUR FRIENDS WAKE|AT THE EDGE OF|DREAMTON. THE|CAMERAS BLINK.",
    /*  3 */ "WELCOME TO|DREAMTON. THE INN|IS OPEN ALL|NIGHT.",
    /*  4 */ "THE FOREST HOLDS|AN ORB. THE BEAR|WEARS IT LIKE|A CROWN.",
    /*  5 */ "THE CAVE IS EAST.|A WARDEN STANDS|IN THE DARK.",
    /*  6 */ "EVERYONE HERE|KNOWS THEIR LINES.|I FORGOT MINE.",
    /*  7 */ "ARE YOU AN EXTRA|OR A LEAD? THEY|NEVER SAY.",
    /*  8 */ "SNOW FALLS ON|FROSTHOLM. NOBODY|REMEMBERS WHO|PAINTED IT.",
    /*  9 */ "THE KING IS HOLLOW.|HIS CROWN IS A|SPOTLIGHT.",
    /* 10 */ "FOUR ORBS OPEN|THE SET. THEN YOU|MEET THE DIRECTOR.",
    /* 11 */ "THE ICE REMEMBERS|EVERY TAKE.",
    /* 12 */ "GRRRR.|THIS IS MY SCENE.",
    /* 13 */ "STONE NEVER|FORGETS ITS MARK.",
    /* 14 */ "COLD OPEN.|YOU DIE IN ACT|ONE.",
    /* 15 */ "BOW TO THE|SPOTLIGHT.",
    /* 16 */ "TAKE ONE.|YOU WERE ALWAYS|MY LEAD.",
    /* 17 */ "THE EMERALD ORB|GLOWS. A CAMERA|GOES DARK.",
    /* 18 */ "THE AMBER ORB|GLOWS. A CAMERA|GOES DARK.",
    /* 19 */ "THE SAPPHIRE ORB|GLOWS. A CAMERA|GOES DARK.",
    /* 20 */ "THE VIOLET ORB|GLOWS. THE SET|WAKES UP.",
    /* 21 */ "A WALL OF LIGHTS|BLOCKS THE WAY.|FOUR ORBS ARE|NEEDED.",
    /* 22 */ "THE LIGHTS DIE.|THE CAMERAS GO|QUIET.",
    /* 23 */ "AUSTIN WAKES.|THE PHONE IS WARM|IN HIS HAND.",
    /* 24 */ "TO BE CONTINUED...|WHEREVER THE|CAMERAS POINT|NEXT.",
    /* 25 */ "THE WINDOW IS|FOGGED. SOMEONE|DREW AN EYE.",
    /* 26 */ "WE ARE ALL|CHARACTERS NOW.",
    /* 27 */ "KEEP MOVING.|THE SHOW IS LIVE.",
};
#define N_TEXTS 28

#include "ldv_maps.inc"

void ldv_job_get(uint8_t id, ldv_job_t *out) BANKED {
    *out = jobs[id];
}

void ldv_wpn_get(uint8_t id, ldv_weapon_t *out) BANKED {
    *out = weapons[id];
}

void ldv_arm_get(uint8_t id, ldv_armor_t *out) BANKED {
    *out = armors[id];
}

void ldv_item_get(uint8_t id, ldv_item_t *out) BANKED {
    *out = items[id];
}

void ldv_spell_get(uint8_t id, ldv_spell_t *out) BANKED {
    *out = spells[id];
}

/* Difficulty, tuned with host/ldv_host_test.c against Final Fantasy-style pacing targets: random battles
 * cost HP and charges, a boss is about a coin flip at its dungeon's lowest intended level and a near-sure
 * win at its highest. Multipliers are in sixteenths and ramp up from the first monster to the last,
 * because the party's growth (gear, hits, spells) outpaced the original table more and more. */
#ifndef LDV_HP_LO
#define LDV_HP_LO 22
#endif
#ifndef LDV_HP_HI
#define LDV_HP_HI 30
#endif
#ifndef LDV_ATK_LO
#define LDV_ATK_LO 21
#endif
#ifndef LDV_ATK_HI
#define LDV_ATK_HI 25
#endif
#ifndef LDV_BHP_LO
#define LDV_BHP_LO 22
#endif
#ifndef LDV_BHP_HI
#define LDV_BHP_HI 34
#endif
#ifndef LDV_BATK_LO
#define LDV_BATK_LO 21
#endif
#ifndef LDV_BATK_HI
#define LDV_BATK_HI 27
#endif
#define FIRST_BOSS 22

void ldv_mon_get(uint8_t id, ldv_mon_t *out) BANKED {
    uint32_t hp;
    uint16_t atk, hm, am;
    *out = mons[id];
    if (out->flags & MF_BOSS) {
        uint8_t k = (uint8_t)(id - FIRST_BOSS);                 /* 0..4 */
        hm = (uint16_t)(LDV_BHP_LO + (LDV_BHP_HI - LDV_BHP_LO) * k / 4);
        am = (uint16_t)(LDV_BATK_LO + (LDV_BATK_HI - LDV_BATK_LO) * k / 4);
    } else {
        hm = (uint16_t)(LDV_HP_LO + (LDV_HP_HI - LDV_HP_LO) * id / (FIRST_BOSS - 1));
        am = (uint16_t)(LDV_ATK_LO + (LDV_ATK_HI - LDV_ATK_LO) * id / (FIRST_BOSS - 1));
    }
    hp = (uint32_t)out->hp * hm / 16;
    atk = (uint16_t)((uint16_t)out->atk * am / 16);
    out->hp = hp > 9999 ? 9999 : (uint16_t)hp;
    out->atk = atk > 250 ? 250 : (uint8_t)atk;
}

void ldv_form_get(uint8_t id, ldv_form_t *out) BANKED {
    if (id >= 40) {
        *out = boss_forms[id - 40];
    } else {
        *out = forms[id];
    }
}

uint8_t ldv_zone_form(uint8_t zone, uint8_t roll) BANKED {
    return zone_pool[zone & 7][roll % 6];
}

uint16_t ldv_exp_need(uint8_t lv) BANKED {
    if (lv < 1) {
        return 0;
    }
    if (lv > LDV_MAX_LV) {
        lv = LDV_MAX_LV;
    }
    return exp_table[lv - 1];
}

uint8_t ldv_shop_get(uint8_t map, uint8_t tile, uint8_t *list) BANKED {
    uint8_t idx = (uint8_t)((map - 1) * 3 + (tile - M_SHOPI));
    uint8_t i = 0;
    while (i < 7 && shop_list[idx][i] != NO) {
        list[i] = shop_list[idx][i];
        i++;
    }
    return i;
}

void ldv_text_get(uint8_t id, char *buf) BANKED {
    const char *s;
    uint8_t i = 0;
    if (id >= N_TEXTS) {
        id = 0;
    }
    s = texts[id];
    while (s[i] && i < 79) {
        buf[i] = s[i];
        i++;
    }
    buf[i] = 0;
}

void ldv_map_get(uint8_t id, ldv_mapinfo_t *out) BANKED {
    *out = map_info[id];
}

uint8_t ldv_map_tile(uint8_t map, uint8_t x, uint8_t y) BANKED {
    const ldv_mapinfo_t *m = &map_info[map];
    if (x >= m->w || y >= m->h) {
        return M_VOID;
    }
    return map_tiles[map_off[map] + (uint16_t)y * m->w + x];
}

uint8_t ldv_world_zone(uint8_t x, uint8_t y) BANKED {
    /* quadrants of the 32x32 world: SW plains, SE east, NW snow, NE castle lands */
    if (y >= 16) {
        return x >= 16 ? 2 : 0;
    }
    return x >= 16 ? 6 : 4;
}

uint8_t ldv_warp_at(uint8_t map, uint8_t x, uint8_t y, ldv_warp_t *out) BANKED {
    uint8_t i;
    for (i = 0; i < N_WARPS; i++) {
        if (warps[i].map == map && warps[i].x == x && warps[i].y == y) {
            *out = warps[i];
            return 1;
        }
    }
    return 0;
}

uint8_t ldv_chest_at(uint8_t map, uint8_t x, uint8_t y, ldv_chest_t *out) BANKED {
    uint8_t i;
    for (i = 0; i < N_CHESTS; i++) {
        if (chests[i].map == map && chests[i].x == x && chests[i].y == y) {
            *out = chests[i];
            return 1;
        }
    }
    return 0;
}

uint8_t ldv_npc_at(uint8_t map, uint8_t x, uint8_t y, ldv_npc_t *out) BANKED {
    uint8_t i;
    for (i = 0; i < N_NPCS; i++) {
        if (npcs[i].map == map && npcs[i].x == x && npcs[i].y == y) {
            *out = npcs[i];
            return 1;
        }
    }
    return 0;
}

uint8_t ldv_boss_at(uint8_t map, uint8_t x, uint8_t y, ldv_boss_t *out) BANKED {
    uint8_t i;
    for (i = 0; i < N_BOSSES; i++) {
        if (bosses[i].map == map && bosses[i].x == x && bosses[i].y == y) {
            *out = bosses[i];
            return 1;
        }
    }
    return 0;
}

/* the world-map door of the dungeon this floor belongs to (for the EXIT item); returns 0 if none */
uint8_t ldv_exit_point(uint8_t map, uint8_t *x, uint8_t *y) BANKED {
    uint8_t i, z = map_info[map].zone;
    for (i = 0; i < N_WARPS; i++) {
        if (warps[i].map == 0 && map_info[warps[i].to_map].zone == z && map_info[warps[i].to_map].kind == MK_DUNGEON) {
            *x = warps[i].x;
            *y = warps[i].y;
            return 1;
        }
    }
    return 0;
}

/* every chest and boss tile on a map, so the map view can draw opened chests and beaten bosses */
uint8_t ldv_flag_cells(uint8_t map, uint8_t *xs, uint8_t *ys, uint8_t *flags, uint8_t *kinds) BANKED {
    uint8_t i;
    uint8_t n = 0;
    for (i = 0; i < N_CHESTS && n < 12; i++) {
        if (chests[i].map == map) {
            xs[n] = chests[i].x;
            ys[n] = chests[i].y;
            flags[n] = chests[i].flag;
            kinds[n] = M_CHEST;
            n++;
        }
    }
    for (i = 0; i < N_BOSSES && n < 12; i++) {
        if (bosses[i].map == map) {
            xs[n] = bosses[i].x;
            ys[n] = bosses[i].y;
            flags[n] = bosses[i].flag;
            kinds[n] = M_ORB;
            n++;
        }
    }
    return n;
}
