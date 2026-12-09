/* Last Daydream V: shared types and constants.
 * Pure C, no hardware calls, so rules and data can also be built on a PC for testing. */

#ifndef LDV_DEFS_H
#define LDV_DEFS_H
#include <stdint.h>

#ifdef __SDCC
#include <gb/gb.h>
#else
#ifndef BANKED
#define BANKED
#endif
#endif

/* ---- sizes ---- */
#define LDV_PARTY 4
#define LDV_MAX_LV 20
#define LDV_MAX_FOES 4
#define LDV_ORDER_MAX 10   /* 4 party + 4 foes + up to 2 boss extra turns */
#define LDV_GOLD_CAP 60000u

#define N_JOBS 6
#define N_SPELLS 10
#define N_ITEMS 6
#define N_WPN 12
#define N_ARM 10
#define N_MON 27
#define N_FORM 40
#define N_MAPS 14
#define N_ZONES 8
#define N_FLAGS 64

/* ---- jobs ---- */
#define J_FIGHTER 0
#define J_THIEF 1
#define J_MONK 2
#define J_REDMAGE 3
#define J_WHITEMAGE 4
#define J_BLACKMAGE 5

/* caster classes */
#define C_NONE 0
#define C_WHITE 1
#define C_BLACK 2
#define C_RED 3

/* ---- status bits ---- */
#define ST_KO 1
#define ST_POISON 2
#define ST_SLEEP 4
#define ST_MUTE 8

/* ---- elements ---- */
#define EL_FIRE 1
#define EL_ICE 2
#define EL_BOLT 4
#define EL_HOLY 8

/* ---- items ---- */
#define I_POTION 0
#define I_HIPOT 1
#define I_ANTIDOTE 2
#define I_REVIVE 3
#define I_TENT 4
#define I_EXIT 5

#define IK_HEAL 0
#define IK_CURE 1
#define IK_RAISE 2
#define IK_TENT 3
#define IK_EXIT 4

/* ---- spells ---- */
#define SK_DMG 0
#define SK_HEAL 1
#define SK_SLEEP 2
#define SK_CURE 3
#define SK_RAISE 4
#define SK_HEALALL 5

#define TG_FOE 0
#define TG_ALLFOE 1
#define TG_ALLY 2
#define TG_ALLALLY 3

/* ---- monster actions ---- */
#define E_ATTACK 0
#define E_DOUBLE 1
#define E_POISON 2
#define E_SLEEP 3
#define E_FIRE 4
#define E_ICE 5
#define E_BOLT 6
#define E_DRAIN 7
#define E_MUTE 8
#define E_HEAL 9
#define E_CRUSH 10
#define E_CUT 11
#define E_CHARGE 12     /* boss: "gathers power" (telegraph, no damage) */
#define E_QUAKE 13      /* boss: the unleashed party-wide blow after a charge */

/* ---- monster flags ---- */
#define MF_BOSS 1
#define MF_UNDEAD 2

/* ---- command kinds ---- */
#define CMD_NONE 0
#define CMD_FIGHT 1
#define CMD_MAGIC 2
#define CMD_ITEM 3
#define CMD_RUN 4

/* ---- battle flags ---- */
#define BF_NORUN 1
#define BF_AMBUSH 2
#define BF_FIRST 4
#define BF_ESCAPED 8

/* ---- event kinds ---- */
#define EV_NONE 0
#define EV_ATTACK 1
#define EV_SPELL 2
#define EV_ITEM 3
#define EV_FOE_ATTACK 4
#define EV_FOE_SKILL 5
#define EV_RUN 6
#define EV_SKIP 7
#define EV_POISON 8

/* ---- event flags ---- */
#define EF_MISS 1
#define EF_CRIT 2
#define EF_KILL 4
#define EF_STATUS 8
#define EF_WEAK 16
#define EF_HEAL 32
#define EF_NOEFFECT 64
#define EF_RESIST 128

/* ---- data records ---- */
typedef struct {
    char name[9];
    uint8_t hp0, hpg;
    uint8_t base[4]; /* str agl int vit at level 1 */
    uint8_t gain[4]; /* quarter points per level */
    uint8_t caster;
} ldv_job_t;

typedef struct {
    char name[9];
    uint8_t atk, hit, jobs;
    uint16_t price;
} ldv_weapon_t;

typedef struct {
    char name[9];
    uint8_t def, jobs;
    uint16_t price;
} ldv_armor_t;

typedef struct {
    char name[9];
    uint8_t kind, pow;
    uint16_t price;
} ldv_item_t;

typedef struct {
    char name[7];
    uint8_t level, kind, pow, elem, target, mask, learn;
} ldv_spell_t;

typedef struct {
    char name[11];
    uint16_t hp;
    uint8_t atk, def, hit, agl;
    uint16_t exp, gold;
    uint8_t weak, resist;
    uint8_t ai[4];
    uint8_t fig, pal, flags;
} ldv_mon_t;

typedef struct {
    uint8_t m[4];
    uint8_t flags;
} ldv_form_t;

typedef struct {
    char name[13];
    uint8_t w, h, kind, pal, zone, inn;
} ldv_mapinfo_t;

typedef struct {
    uint8_t map, x, y, to_map, to_x, to_y, need;
} ldv_warp_t;

typedef struct {
    uint8_t map, x, y, kind, id;
    uint16_t qty;
    uint8_t flag;
} ldv_chest_t;

typedef struct {
    uint8_t map, x, y, text;
} ldv_npc_t;

typedef struct {
    uint8_t map, x, y, form, flag, text;
} ldv_boss_t;

/* ---- saved game state ---- */
typedef struct {
    uint8_t job, lv;
    uint16_t exp;
    uint16_t hp, mhp;
    uint8_t str, agl, intl, vit;
    uint8_t wpn, arm;
    uint8_t status;
    uint8_t mp[3], mmax[3];
} ldv_member_t;

typedef struct {
    ldv_member_t m[LDV_PARTY];
    uint16_t gold;
    uint8_t items[N_ITEMS];
    uint8_t wpns[N_WPN];
    uint8_t arms[N_ARM];
    uint8_t flags[N_FLAGS / 8];
    uint8_t map, x, y;
    uint8_t home_map, home_x, home_y;
    uint16_t steps;
    uint8_t cash_paid;
} ldv_game_t;

/* ---- battle state ---- */
typedef struct {
    uint8_t id;
    uint16_t hp;
    uint8_t status;
    uint8_t turn, charge;   /* boss scripts: turns taken, and "gathering power" */
} ldv_foe_t;

typedef struct {
    uint8_t kind, actor, ntar;
    uint8_t arg;
    uint8_t tar[4];
    uint16_t val[4];
    uint8_t flag[4];
    uint8_t hits;
} ldv_event_t;

typedef struct {
    uint8_t nfoe;
    ldv_foe_t foe[LDV_MAX_FOES];
    ldv_mon_t mon[LDV_MAX_FOES];
    uint8_t cmd[LDV_PARTY], carg[LDV_PARTY], ctgt[LDV_PARTY];
    uint8_t flags;
    uint8_t order[LDV_ORDER_MAX];
    uint8_t ocount, opos;
    uint16_t tot_exp, tot_gold;
    uint8_t form;
} ldv_battle_t;

/* ---- flag helpers (story flags, chests, bosses) ---- */
#define FLAG_ORB0 56 /* four orbs: 56..59 */
#define FLAG_DIRECTOR 60


/* ---- metatile ids (16x16 map cells) ---- */
#define M_GRASS 0
#define M_FOREST 1
#define M_MOUNT 2
#define M_WATER 3
#define M_SNOW 4
#define M_TOWN 5
#define M_CAVE 6
#define M_CASTLE 7
#define M_BRIDGE 8
#define M_ROAD 9
#define M_FLOOR 10
#define M_WALL 11
#define M_STAIRS 12
#define M_CHEST 13
#define M_CHESTO 14
#define M_DOOR 15
#define M_COUNTER 16
#define M_INN 17
#define M_SHOPI 18
#define M_SHOPW 19
#define M_SHOPA 20
#define M_NPC 21
#define M_ORB 22
#define M_DECOR 23
#define M_VOID 24
#define M_COUNT 25

/* map kinds */
#define MK_WORLD 0
#define MK_TOWN 1
#define MK_DUNGEON 2

/* chest kinds */
#define CK_GOLD 0
#define CK_ITEM 1
#define CK_WPN 2
#define CK_ARM 3

/* job bit masks for equipment */
#define JM_F 1
#define JM_T 2
#define JM_M 4
#define JM_R 8
#define JM_W 16
#define JM_B 32
#define JM_ALL 63

extern ldv_game_t ldv_g;

#endif
