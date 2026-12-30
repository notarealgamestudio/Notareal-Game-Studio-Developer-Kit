// Memphis Sigil: North Memphis - street campaign layer.
//   GTA-style slice on the 3D open world, set in real North Memphis: Smokey City, Frayser, Raleigh and
//   Hyde Park. Four original street gangs hold the four districts, guns with ammo and auto-aim, six occult
//   talismans / rings / jewelry with equip effects, and the eight sigil tapes as collectible lore artifacts.
//   The urban legend (in the 1997 story: the block says eight Memphis rap tapes trap murder victims' souls) is
//   told as a legend and debunked in the satchel's LORE page: cheap 4-tracks, worn cassettes, a TR-808 and
//   horror movie samples. The real 1990s history the story leans on (Juicy J and DJ Paul, Crunchy Black,
//   Tommy Wright III, Children of the Corn, Evil Pimp) is told factually, never as an accusation.
//   Real tape releases are used as artifact names only; the gangs, deaths and cult are original fiction.
#include "icw.h"
#include "street.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

#include "font_ui_bin.h"
#include "font_big_bin.h"

#define N_TAPES 8
#define N_RELICS 6
#define N_WEAP 3
#define N_DIST 4
#define N_ENEMY 4
#define N_PICK 20

/* ---- state (kept global so emulator probes can read it by ELF symbol) */
int st_hp = 100, st_maxhp = 100;
int st_ammo[N_WEAP] = { 24, 0, 0 };
int st_have_mask = 1;          // bit 0 pistol (always), bit 1 shotgun, bit 2 SMG
int st_weapon = 0;
int st_tape_mask = 0, st_relic_mask = 0, st_equip = -1;
int st_kills = 0, st_heat = 0, st_heat_cd = 1500;
int st_shots = 0, st_hits = 0;
int st_satchel = 0, st_tab = 0, st_sel = 0;
int st_district = 0;
int st_wasted = 0;
int st_busted = 0;                 /* times the MPD has run your name */
int st_samples = 0;                /* sigil samples off crew leaders for the TAPE LAB */
static int card_kind = 0, card_t = 0;   /* WASTED / BUSTED card: 1 wasted, 2 busted */
#define N_BLOOD 14
static float blood_x[N_BLOOD], blood_z[N_BLOOD];
static int blood_n;                /* blood pools under the bodies, kept for the visit */
int st_style = 0;                  /* player look 0..2, set by the barbers (session only) */
int st_dice_wins = 0;              /* the dice crate at Smokey City, saved in byte 23 */
int ms_end_choice = 0;             /* 0 none, 1 the tapes burned, 2 the tapes kept */
/* scripted story mission state (see ChapterDef below) */
enum { MS_SCENE, MS_KILL, MS_RELIC, MS_TAPES, MS_DONE };
enum { STY_NONE, STY_PROLOGUE, STY_CHAPTER, STY_CLEAR, STY_ENDING, STY_CHOICE };
int ms_chapter = 0, ms_step = 0, ms_gang_kills = 0, ms_complete = 0;
int ms_scene = STY_NONE, ms_page = 0, ms_scene_ch = 0;   /* the story card that is up (globals so a test can read them) */
static int ms_started = 0, ms_msg_hold = 0;
float st_px = 0, st_pz = 0, st_pyaw = 180;
static int st_has_save = 0;          /* a save was loaded: the world resumes at st_px/st_pz in st_district */
static u32 st_taken_load;            /* pickup taken bits from the save, applied when the pickup tables exist */
static u8 st_gang_hp[N_ENEMY], st_gang_alive[N_ENEMY], st_gang_x[N_ENEMY], st_gang_z[N_ENEMY];   /* saved crew, waiting for street_restore_gang */
static u16 st_gang_dead[N_ENEMY];
static int st_gang_ok = 0, st_gang_dist = 0;
int st_fx_t = 0, st_muzzle = 0;
static float st_fx_x, st_fx_z, st_muz_x, st_muz_z;
static int shoot_cd, regen_t, regen_acc;

/* the eight tapes of the 2017 4chan sigil legend; track names and real facts follow Jack the Artisan's video essay */
typedef struct { const char *name, *shortn, *legend, *track, *truth, *where; } TapeDef;
static const TapeDef TAPES[N_TAPES] = {
    { "MANIAC - WORLD OF A PSYCHO 94", "WORLD OF A PSYCHO",
      "LEGEND: A SCREAM REPEATS ON THE LAST TRACK.",
      "HELLRAISER",
      "TRUTH: 1994. DRONING BEAT OVER MURDER RAPS. COVER: PLASTIC THRONE.", "SMOKEY CITY" },
    { "LIL RAMSEY - GOIN UNDERCOVER 94", "GOIN UNDERCOVER",
      "LEGEND: PLAY IT BACKWARDS AND IT SPEAKS A NAME.",
      "LOSING MY MIND",
      "TRUTH: 1994. TOMMY WRIGHT III PROD. FAN COVER. R.I.P. LIL RAMSEY.", "SMOKEY CITY" },
    { "PSYCHO - THE RETURN OF PSYCHO 95", "THE RETURN OF PSYCHO",
      "LEGEND: THE SAMPLE LOOPS AND THE ROOM TURNS COLD.",
      "THE SMELL OF THE SMOKE",
      "TRUTH: 1995. FRONT: RISING FROM A GRAVE. BACK: A TRAIN AT NIGHT.", "FRAYSER" },
    { "TEN WANTED MEN - WANTED D.O.A. 95", "WANTED DEAD OR ALIVE",
      "LEGEND: TEN VOICES. ONE WAS ALREADY DEAD.",
      "JUNKIE JUNK",
      "TRUTH: 1995, TOMMY WRIGHT III. NAMES FOUR CORNERS IN WHITEHAVEN.", "FRAYSER" },
    { "CHILDREN OF CORN - THE SINGLE 95", "THE SINGLE",
      "LEGEND: A RALEIGH BOY CUT THIS THE WEEK HE DIED.",
      "DEEP INTO THE WOODS",
      "TRUTH: 1995. THE SCARIEST: DRONE, SCREAMS, BAD MIX. LIL GRIMM CUT IT.", "RALEIGH" },
    { "H.O.H. - LIVIN IN A CASKET 95", "LIVIN IN A CASKET",
      "LEGEND: FOUND IN A CASKET, PLAYING TO NOBODY.",
      "LIVIN IN A CASKET",
      "TRUTH: 1995. BEST PRODUCED: G-FUNK MEETS TRAP. HARDLY SCARY.", "RALEIGH" },
    { "MR TINIMAINE - 19 TINI 5 95", "19 TINI 5",
      "LEGEND: PLAYS A SONG NOBODY CUT, IN AN EMPTY ROOM.",
      "VOICES IN MY HEAD",
      "TRUTH: 1995. PYRAMID AND LEPRECHAUN COVER. FIRST TAPES WERE BLANK.", "HYDE PARK" },
    { "N.O.D. - NIGGAZ OF DESTRUCTION 96", "NIGGAZ OF DESTRUCTION",
      "LEGEND: THE HEAVIEST. IT STOPS WHEN SOMEONE WILL DIE.",
      "NIGGAZ OF DESTRUCTION",
      "TRUTH: 1996, TOMMY WRIGHT III. SIX TRACKS. PIANO AND PITCHED VOICES.", "HYDE PARK" },
};

typedef struct { const char *name, *kind, *effect, *desc, *where; } RelicDef;
static const RelicDef RELICS[N_RELICS] = {
    { "CASKET NAIL", "TALISMAN", "+50% GUN DAMAGE", "PRISED FROM THE LID OF A CHILD'S COFFIN.", "SMOKEY CITY" },
    { "OBSIDIAN SIGNET", "RING", "+25 MAX HEALTH", "BLACK STONE SET IN A DEAD MAN'S GOLD.", "FRAYSER" },
    { "808 COWBELL CHARM", "TALISMAN", "FIRE 35% FASTER", "A COWBELL THAT RINGS WITHOUT A HAND.", "RALEIGH" },
    { "WOLF RIVER TOOTH", "TALISMAN", "FAST HEALTH REGEN", "ONE TOOTH FROM SOMETHING IN THE RIVER.", "HYDE PARK" },
    { "RED-LIGHT BAND", "RING", "+50% CASH FROM KILLS", "IT GLOWS UNDER THE CRYPT STUDIO'S RED LIGHT.", "FRAYSER" },
    { "GOLD GRILL CHAIN", "JEWELRY", "-35% DAMAGE TAKEN", "A PAWN-SHOP CHAIN THAT DRINKS BULLETS.", "HYDE PARK" },
};

typedef struct { const char *name; int dmg, rate, range, ammo_max; } WeaponDef;
static const WeaponDef WPN[N_WEAP] = {
    { "PISTOL", 22, 16, 12, 120 },
    { "SHOTGUN", 58, 34, 9, 40 },
    { "SMG", 11, 5, 11, 180 },
};
static const char *const WSHORT[N_WEAP] = { "PST", "SHOT", "SMG" };

static const char *const GANGS[N_DIST] = { "SMOKE CITY CREW", "FRAYSER HOUNDS", "RALEIGH SYNDICATE", "HYDE PARK KINGS" };
static const char *const BOSSN[N_DIST] = { "KILO", "TEX", "COUNT", "REVEREND" };   /* the leader of each crew */
/* where a beaten crew's leader runs to hide: the north road, the motel strip, the old lot, the river end */
static const float HIDE[N_DIST][2] = { { -4.0f, -30.0f }, { 0.0f, -28.0f }, { -22.0f, -2.0f }, { 0.0f, 30.0f } };
static const char *const HIDEN[N_DIST] = { "THE NORTH ROAD", "THE MOTEL STRIP", "THE OLD LOT", "THE RIVER END" };

typedef struct { float x, z, hx, hz, yaw, walk, speed; int hp, maxhp, cd, dead_t; u8 alive, leader; } Gang;
static Gang en[N_DIST][N_ENEMY];
static const float ESPAWN[N_DIST][N_ENEMY][2] = {
    { { 8, 2 }, { -12, 2 }, { -0.5f, 28 }, { 28, 4 } },
    { { -2, -24 }, { 4, 10 }, { 28, 8 }, { -6, 0 } },
    { { -10, 4 }, { 12, 4 }, { 28, 6 }, { -24, 10 } },
    { { -4, -6 }, { 8, 6 }, { 24, 10 }, { -6, 18 } },
};
static const float SAFE[N_DIST][2] = { { 0, 18 }, { 0, 30 }, { 0, 0 }, { 0, 0 } };   // where you wake up after WASTED (Crump: in the lot, off the bus stop, whose prompt would pin you)
static Look glook[N_DIST];

enum { PK_TAPE, PK_RELIC, PK_WEAPON, PK_AMMO };
typedef struct { u8 kind, arg, taken, id; float x, z; } Pickup;   /* id = PKDEF index, used by the save taken bits */
typedef struct { u8 district; const char *label; Pickup p[8]; int n; } PickupList;
static PickupList PK[N_DIST];
/* the pickup tables are rebuilt in street_init so the taken flags survive a world_run restart */
static const struct { u8 kind, arg, district; float x, z; } PKDEF[N_PICK] = {
    { PK_TAPE, 0, 0, -30, 4 },      { PK_TAPE, 1, 0, 0, 4 },
    { PK_RELIC, 0, 0, -30, -4 },    { PK_WEAPON, 1, 0, 34, 8 },     { PK_AMMO, 0, 0, 4, -6 },
    { PK_TAPE, 2, 1, -4, -30 },     { PK_TAPE, 3, 1, 36, 8 },
    { PK_RELIC, 1, 1, -6, 6 },      { PK_RELIC, 4, 1, 24, -12 },   { PK_WEAPON, 2, 1, 4, 34 },  { PK_AMMO, 0, 1, -6, 34 },
    { PK_TAPE, 4, 2, -30, 6 },      { PK_TAPE, 5, 2, 30, 28 },
    { PK_RELIC, 2, 2, 0, 20 },      { PK_AMMO, 0, 2, -10, 24 },
    { PK_TAPE, 6, 3, -6, 34 },      { PK_TAPE, 7, 3, 36, 10 },
    { PK_RELIC, 3, 3, 0, 12 },      { PK_RELIC, 5, 3, -6, -10 },   { PK_AMMO, 0, 3, 0, 34 },
};
static int inited;
static u32 srng = 0x901901u;
static int srnd(int n) { srng = srng * 1664525u + 1013904223u; return (int)((srng >> 16) % (u32)n); }

static void st_wrap(u16 *fb, int x, int *y, int w, const char *s, u16 col, int lh, int ymax)
{
    char line[64], word[24];
    int ll = 0, wl = 0, cx = 0;
    for (int i = 0;; i++) {
        char ch = s[i];
        if (ch == ' ' || ch == 0) {
            word[wl] = 0;
            int ww = text_width(font_ui_bin, word) + 4;
            if (cx + ww > w && ll) {
                line[ll] = 0;
                if (*y <= ymax) draw_text(fb, font_ui_bin, x, *y, line, col);
                *y += lh; ll = 0; cx = 0;
            }
            for (int k = 0; k < wl; k++) line[ll++] = word[k];
            line[ll++] = ' '; cx += ww; wl = 0;
            if (ch == 0) break;
        } else if (wl < 23) word[wl++] = ch;
    }
    line[ll] = 0;
    if (*y <= ymax) draw_text(fb, font_ui_bin, x, *y, line, col);
    *y += lh;
}

int street_satchel_open(void) { return st_satchel; }

static void spawn_district(int d)
{
    for (int i = 0; i < N_ENEMY; i++) {
        Gang *g = &en[d][i];
        g->hx = ESPAWN[d][i][0]; g->hz = ESPAWN[d][i][1];
        g->x = g->hx; g->z = g->hz;
        g->yaw = 180; g->walk = 0; g->speed = 0;
        g->leader = (u8)(i == N_ENEMY - 1);
        g->maxhp = g->leader ? 95 : 50;
        g->hp = g->maxhp;
        g->cd = 30 + i * 17; g->dead_t = 0; g->alive = 1;
    }
}

/* the pickup taken flags of the loaded save (st_taken_load) go into the pickup tables */
static void st_apply_taken(void)
{
    for (int d = 0; d < N_DIST; d++)
        for (int i = 0; i < PK[d].n; i++) {
            Pickup *p = &PK[d].p[i];
            p->taken = (u8)((st_taken_load >> (p->id & 31)) & 1);
        }
}

void street_init(void)
{
    if (inited) return;
    inited = 1;
    memset(PK, 0, sizeof PK);
    for (int i = 0; i < N_PICK; i++) {
        int d = PKDEF[i].district;
        Pickup *p = &PK[d].p[PK[d].n++];
        p->kind = PKDEF[i].kind; p->arg = PKDEF[i].arg; p->taken = 0; p->x = PKDEF[i].x; p->z = PKDEF[i].z; p->id = (u8)i;
    }
    for (int d = 0; d < N_DIST; d++) PK[d].district = (u8)d;
    st_apply_taken();
    /* four gang looks: original crews with their own colours, all built on the town body builder */
    npc_look(&glook[0], 0, 7, HAIR_SHORT, 0, 1, 2, 4, 4, 4, 1.00f, 1.02f);   // Smoke City Crew: black on black
    npc_look(&glook[1], 0, 6, HAIR_MULLET, 0, 1, 1, 0, 4, 5, 1.01f, 1.04f);  // Frayser Hounds: red top
    npc_look(&glook[2], 0, 8, HAIR_SHORT, 0, 1, 0, 3, 2, 4, 0.99f, 1.00f);   // Raleigh Syndicate: green
    npc_look(&glook[3], 0, 7, HAIR_BALD, 0, 1, 3, 6, 4, 0, 1.02f, 1.06f);     // Hyde Park Kings: gold
    shoot_cd = 0; regen_t = 0; regen_acc = 0;
}

/* ---- the save block (44 bytes; caw.c keeps it in SaveData; an old 456-byte save has no block) --------------
 * 0-3 pickup taken bits (PKDEF index), 4-7 player spot in quarter metres (two s16), 8 HP, 9-11 ammo
 * (pistol/shotgun/SMG), 12 guns owned, 13 current gun, 14 tapes, 15 relics, 16 equipped relic + 1 (0 none),
 * 17 story complete, 18-20 chapter, step, chapter kills, 21 prologue done, 22 district, 23 dice wins.
 * 24-39 the saved district's crew, 4 bytes a member: HP (0..95) | 0x80 alive, dead timer / 8, x and z in
 * half metres (s8); 40 = 1 when these bytes and the car are present; 41-43 car x, z (s8 half metres) and
 * heading / 2 (world_car_save). HP 0 at byte 8 means no street state yet (an old save). */
static int st_s8(float v) { int q = (int)(v * 2.0f + (v < 0 ? -0.5f : 0.5f)); return q < -128 ? -128 : q > 127 ? 127 : q; }
void street_save_state(u8 out[STREET_SAVE_BYTES])
{
    memset(out, 0, STREET_SAVE_BYTES);
    u32 taken = 0;
    if (inited)
        for (int d = 0; d < N_DIST; d++)
            for (int i = 0; i < PK[d].n; i++)
                if (PK[d].p[i].taken) taken |= 1u << (PK[d].p[i].id & 31);
    int xx = (int)(st_px * 4.0f + (st_px < 0 ? -0.5f : 0.5f)), zz = (int)(st_pz * 4.0f + (st_pz < 0 ? -0.5f : 0.5f));
    if (xx < -32768) xx = -32768; else if (xx > 32767) xx = 32767;
    if (zz < -32768) zz = -32768; else if (zz > 32767) zz = 32767;
    out[0] = (u8)taken; out[1] = (u8)(taken >> 8); out[2] = (u8)(taken >> 16); out[3] = (u8)(taken >> 24);
    out[4] = (u8)xx; out[5] = (u8)((u16)xx >> 8); out[6] = (u8)zz; out[7] = (u8)((u16)zz >> 8);
    int hp = st_hp; if (hp < 1) hp = 1; else if (hp > 255) hp = 255;
    out[8] = (u8)hp;
    out[9] = (u8)st_ammo[0]; out[10] = (u8)st_ammo[1]; out[11] = (u8)st_ammo[2];
    out[12] = (u8)st_have_mask; out[13] = (u8)st_weapon;
    out[14] = (u8)st_tape_mask; out[15] = (u8)st_relic_mask;
    out[16] = (u8)(st_equip + 1);
    out[17] = (u8)(ms_complete ? 1 : 0);
    out[18] = (u8)ms_chapter; out[19] = (u8)ms_step; out[20] = (u8)ms_gang_kills;
    out[21] = (u8)(ms_started ? 1 : 0); out[22] = (u8)st_district;
    out[23] = (u8)(st_dice_wins > 255 ? 255 : st_dice_wins);
    if (inited) {
        int gd = st_district; if (gd < 0 || gd >= N_DIST) gd = 0;
        for (int i = 0; i < N_ENEMY; i++) {
            const Gang *g = &en[gd][i];
            int ghp = g->hp; if (ghp < 0) ghp = 0; else if (ghp > 95) ghp = 95;
            out[STREET_GANG_OFF + i * 4 + 0] = (u8)(ghp | (g->alive ? 0x80 : 0));
            int dt = g->dead_t; if (dt < 0) dt = 0; else if (dt > 1200) dt = 1200;
            out[STREET_GANG_OFF + i * 4 + 1] = (u8)(dt / 8);
            out[STREET_GANG_OFF + i * 4 + 2] = (u8)(s8)st_s8(g->x);
            out[STREET_GANG_OFF + i * 4 + 3] = (u8)(s8)st_s8(g->z);
        }
        out[STREET_EXT_AT] = 1;                 /* gang and car are in the block; world_car_save writes 41-43 */
    }
}

int street_state_present(const u8 in[STREET_SAVE_BYTES]) { return in[8] != 0; }

void street_load_state(const u8 in[STREET_SAVE_BYTES])
{
    u32 taken = (u32)in[0] | ((u32)in[1] << 8) | ((u32)in[2] << 16) | ((u32)in[3] << 24);
    s16 xx = (s16)((u16)in[4] | ((u16)in[5] << 8)), zz = (s16)((u16)in[6] | ((u16)in[7] << 8));
    st_have_mask = in[12] | 1;                      /* the pistol is always owned */
    for (int w = 0; w < N_WEAP; w++) {
        st_ammo[w] = in[9 + w];
        if (st_ammo[w] > WPN[w].ammo_max) st_ammo[w] = WPN[w].ammo_max;
        if (!(st_have_mask & (1 << w))) st_ammo[w] = 0;
    }
    st_weapon = in[13]; if (st_weapon >= N_WEAP || !(st_have_mask & (1 << st_weapon))) st_weapon = 0;
    st_tape_mask = in[14];
    st_relic_mask = in[15] & 0x3f;
    st_equip = (int)in[16] - 1;
    if (st_equip < -1 || st_equip >= N_RELICS || (st_equip >= 0 && !(st_relic_mask & (1 << st_equip)))) st_equip = -1;
    st_maxhp = (st_equip == 1) ? 125 : 100;
    st_hp = in[8]; if (st_hp < 1) st_hp = 1; else if (st_hp > st_maxhp) st_hp = st_maxhp;
    ms_complete = in[17] ? 1 : 0;
    ms_chapter = in[18]; if (ms_chapter >= N_DIST) ms_chapter = 0;
    ms_step = in[19]; ms_gang_kills = in[20]; if (ms_gang_kills > 4) ms_gang_kills = 4;
    if (ms_step > MS_TAPES) {                        /* saved on the frame a chapter cleared */
        ms_step = MS_SCENE; ms_gang_kills = 0;
        if (ms_chapter < N_DIST - 1) ms_chapter++;
    }
    if (ms_complete) { ms_chapter = N_DIST - 1; ms_step = MS_DONE; ms_gang_kills = 4; }
    ms_started = in[21] ? 1 : 0;
    ms_scene = STY_NONE; ms_page = 0; ms_scene_ch = 0; ms_msg_hold = 0;   /* a card is never left open on load */
    st_district = in[22]; if (st_district >= N_DIST) st_district = 0;
    st_dice_wins = in[23];
    st_px = xx / 4.0f; st_pz = zz / 4.0f; st_pyaw = 180;
    st_heat = 0; st_heat_cd = 1500; shoot_cd = 0; regen_t = 0; regen_acc = 0;
    st_satchel = 0; st_tab = 0; st_sel = 0;
    st_kills = 0; st_wasted = 0; st_shots = 0; st_hits = 0;
    st_taken_load = taken; st_has_save = 1;
    st_gang_ok = 0;
    if (in[STREET_EXT_AT] != 0) {                    /* saved crew of the saved district; applied after the fresh spawn */
        st_gang_dist = st_district;
        for (int i = 0; i < N_ENEMY; i++) {
            u8 b0 = in[STREET_GANG_OFF + i * 4 + 0];
            st_gang_hp[i] = (u8)(b0 & 0x7f); st_gang_alive[i] = (u8)((b0 & 0x80) ? 1 : 0);
            st_gang_dead[i] = (u16)in[STREET_GANG_OFF + i * 4 + 1] * 8;
            st_gang_x[i] = (u8)(s8)in[STREET_GANG_OFF + i * 4 + 2];
            st_gang_z[i] = (u8)(s8)in[STREET_GANG_OFF + i * 4 + 3];
        }
        st_gang_ok = 1;
    }
    if (inited) st_apply_taken();
}

void street_new_game(void)
{
    st_hp = 100; st_maxhp = 100; st_ammo[0] = 24; st_ammo[1] = st_ammo[2] = 0;
    st_have_mask = 1; st_weapon = 0; st_tape_mask = 0; st_relic_mask = 0; st_equip = -1;
    st_kills = 0; st_heat = 0; st_heat_cd = 1500; st_shots = 0; st_hits = 0; st_wasted = 0;
    st_satchel = 0; st_tab = 0; st_sel = 0; st_district = 0;
    st_style = 0; st_dice_wins = 0; ms_end_choice = 0;
    st_px = 0; st_pz = 0; st_pyaw = 180;
    ms_chapter = 0; ms_step = MS_SCENE; ms_gang_kills = 0; ms_complete = 0; ms_started = 0; ms_msg_hold = 0;
    ms_scene = STY_NONE; ms_page = 0; ms_scene_ch = 0;
    shoot_cd = 0; regen_t = 0; regen_acc = 0;
    st_has_save = 0; st_taken_load = 0; st_gang_ok = 0;
    if (inited) {
        for (int d = 0; d < N_DIST; d++) { for (int i = 0; i < PK[d].n; i++) PK[d].p[i].taken = 0; spawn_district(d); }
    }
}

int street_resume_district(void) { return st_has_save && st_district >= 0 && st_district < N_DIST ? st_district : -1; }

int street_resume_place(float *px, float *pz, float *pyaw)
{
    if (!st_has_save) return 0;
    *px = st_px; *pz = st_pz; *pyaw = st_pyaw;
    return 1;
}

void street_place(float x, float z) { st_px = x; st_pz = z; }

/* put the saved crew of the saved district back over the fresh spawn (world_run calls this after street_enter_district) */
void street_restore_gang(void)
{
    if (!st_gang_ok) return;
    st_gang_ok = 0;
    if (st_gang_dist != st_district || st_district < 0 || st_district >= N_DIST) return;
    for (int i = 0; i < N_ENEMY; i++) {
        Gang *g = &en[st_district][i];
        g->alive = st_gang_alive[i];
        g->hp = (int)st_gang_hp[i];
        if (g->alive) { if (g->hp < 1) g->hp = 1; if (g->hp > g->maxhp) g->hp = g->maxhp; }
        else g->hp = 0;
        g->dead_t = (int)st_gang_dead[i];
        g->x = (s8)st_gang_x[i] / 2.0f; g->z = (s8)st_gang_z[i] / 2.0f;
        g->speed = 0;
    }
}

/* read-only summary of a saved street block: chapter (0..3), story complete, tapes found (0..8), district */
void street_block_info(const u8 in[STREET_SAVE_BYTES], int *chapter, int *done, int *tapes, int *district)
{
    int c = 0, d = 0, tp = 0, dn = 0;
    if (in[8] != 0) {
        c = in[18]; if (c >= N_DIST) c = 0;
        dn = in[17] ? 1 : 0;
        for (int i = 0; i < N_TAPES; i++) if (in[14] & (1 << i)) tp++;
        d = in[22]; if (d >= N_DIST) d = 0;
        if (dn) c = N_DIST - 1;
    }
    if (chapter) *chapter = c;
    if (done) *done = dn;
    if (tapes) *tapes = tp;
    if (district) *district = d;
}

/* A crew rolls up on the player once a chapter is under way: up to three living members of the block's crew
 * are moved onto the road around the player and their corner becomes that spot, so they close in at once.
 * The first job (the chapter scene) is quiet, so the street is calm until the player takes it. Returns how many. */
int street_mission_active(void) { return ms_started && ms_step != MS_SCENE && ms_step != MS_DONE; }
int street_ambush(float px, float pz, int d)
{
    if (d < 0 || d >= N_DIST) return 0;
    static const float OX[3] = { 2.5f, -2.5f, 2.2f }, OZ[3] = { -8.0f, 8.0f, 9.0f };
    int n = 0;
    for (int i = 0; i < N_ENEMY && n < 3; i++) {
        Gang *g = &en[d][i];
        if (!g->alive) continue;
        float x = px + OX[n], z = pz + OZ[n];
        if (x < -34) x = -34; else if (x > 34) x = 34;
        if (z < -34) z = -34; else if (z > 34) z = 34;
        g->x = x; g->z = z; g->hx = x; g->hz = z;
        g->hp = g->maxhp; g->cd = 24 + srnd(24); g->dead_t = 0;
        n++;
    }
    return n;
}

void street_enter_district(int d)
{
    if (d < 0 || d >= N_DIST) d = 0;
    st_district = d;
    blood_n = 0;
    spawn_district(d);
    static const char *const ENTER[N_DIST] = {
        "SMOKEY CITY: SMOKE CITY CREW TURF.",
        "FRAYSER: FRAYSER HOUNDS TURF.",
        "RALEIGH: RALEIGH SYNDICATE TURF.",
        "HYDE PARK: HYDE PARK KINGS TURF.",
    };
    life_say(ENTER[d]);
}

static void wasted(float *px, float *pz, float *pyaw)
{
    money -= 50; if (money < 0) money = 0;
    st_hp = st_maxhp; st_heat = 0; st_heat_cd = 1500;
    spawn_district(st_district);
    *px = SAFE[st_district][0]; *pz = SAFE[st_district][1]; *pyaw = 180;
    st_wasted++;
    st_px = *px; st_pz = *pz; st_pyaw = 180;      /* the save keeps the spot you wake up at, not where you fell */
    life_say("WASTED. THE BLOCK TAKES $50.");
    card_kind = 1; card_t = 150;                 /* the WASTED card holds the pad for two seconds */
    sfx(SFX_BAIL);
    game_save();
}

static void apply_equip(int old)
{
    if (old == 1 || st_equip == 1) {
        int was = st_maxhp;
        st_maxhp = (st_equip == 1) ? 125 : 100;
        if (was < st_maxhp) st_hp += st_maxhp - was;
        if (st_hp > st_maxhp) st_hp = st_maxhp;
    }
}

static void kill_enemy(Gang *g, int d)
{
    g->alive = 0; g->dead_t = 0;
    if (blood_n < N_BLOOD) { blood_x[blood_n] = g->x; blood_z[blood_n] = g->z; blood_n++; }
    st_kills++;
    if (!ms_complete && ms_step == MS_KILL && d == ms_chapter && ms_gang_kills < 4) ms_gang_kills++;
    int reward = 25 + srnd(20) + (g->leader ? 60 : 0);
    if (st_equip == 4) reward = reward * 3 / 2;
    money += reward;
    if (st_heat < 5) st_heat++;
    st_heat_cd = 1500;
    if (g->leader) {
        st_samples++;
        if (st_samples > 4) st_samples = 4;
        char b[48]; snprintf(b, sizeof b, "%s DOWN. SIGIL SAMPLE %d/4.", BOSSN[d], st_samples); life_say(b);
    }
    else life_say("GANG MEMBER DOWN.");
    /* the crew's leader runs when only he is left: he hides across the district and the player hunts him */
    if (!ms_complete && ms_step == MS_KILL && d == ms_chapter && ms_gang_kills == 3) {
        Gang *ld = &en[d][N_ENEMY - 1];
        if (ld != g && ld->alive) {
            ld->hx = HIDE[d][0]; ld->hz = HIDE[d][1]; ld->x = ld->hx; ld->z = ld->hz; ld->cd = 30; ld->speed = 0;
            char hb[64]; snprintf(hb, sizeof hb, "%s RAN FOR %s. FIND HIM.", BOSSN[d], HIDEN[d]); life_say(hb); sfx(SFX_BELL);
        }
    }
    sfx(g->leader ? SFX_HIT_HV : SFX_HIT);
    if (g->leader) sfx(SFX_TAPE);               /* the tape drags to a stop: the block hears it */
    game_save();
}

static void street_fire(float px, float pz, float pyaw, int d);
/* Drive-by: R from the driver's seat. The shot takes the nearest live crew member it can see from the car,
 * otherwise it goes straight down the bonnet. Same gun, same ammo and the same cooldown as firing on foot. */
int street_car_fire(float px, float pz, float yaw)
{
    if (shoot_cd > 0) return 0;
    int d = st_district; if (d < 0 || d >= N_DIST) d = 0;
    int w = st_weapon; if (w < 0 || w >= N_WEAP) w = 0;
    float range = (float)WPN[w].range + 2.0f, bd = range * range;
    Gang *best = 0;
    for (int i = 0; i < N_ENEMY; i++) {
        Gang *g = &en[d][i]; if (!g->alive) continue;
        float dx = g->x - px, dz = g->z - pz, d2 = dx * dx + dz * dz;
        if (d2 < bd && d2 > 0.2f) { bd = d2; best = g; }
    }
    float aim = yaw;
    if (best) aim = atan2f(best->x - px, best->z - pz) * 57.3f;
    st_district = d; st_px = px; st_pz = pz; st_pyaw = aim;
    street_fire(px, pz, aim, d);
    return 1;
}

static void street_fire(float px, float pz, float pyaw, int d)
{
    int w = st_weapon;
    if (w < 0 || w >= N_WEAP) w = st_weapon = 0;
    int rate = WPN[w].rate;
    if (st_equip == 2) rate = rate * 65 / 100;
    if (rate < 2) rate = 2;
    shoot_cd = rate;
    if (st_ammo[w] <= 0) {
        /* dry click, or a close pistol-whip when a body is right there */
        Gang *best = 0; float bd = 2.3f;
        for (int i = 0; i < N_ENEMY; i++) {
            Gang *g = &en[d][i]; if (!g->alive) continue;
            float dx = g->x - px, dz = g->z - pz, dd = sqrtf(dx * dx + dz * dz);
            if (dd < bd) { bd = dd; best = g; }
        }
        if (best) {
            best->hp -= 8; st_hits++;
            st_fx_x = best->x; st_fx_z = best->z; st_fx_t = 5; st_muzzle = 3;
            st_muz_x = best->x; st_muz_z = best->z;
            if (best->hp <= 0) kill_enemy(best, d);
        } else life_say("CLICK. NO AMMO.");
        sfx(SFX_UI);
        return;
    }
    st_shots++;
    float fx = sinf(pyaw / 57.3f), fz = cosf(pyaw / 57.3f);
    Gang *best = 0; float bd = 1e9f, bdist = 0;
    float range = (float)WPN[w].range;
    for (int i = 0; i < N_ENEMY; i++) {
        Gang *g = &en[d][i]; if (!g->alive) continue;
        float dx = g->x - px, dz = g->z - pz, d2 = dx * dx + dz * dz;
        if (d2 > range * range) continue;
        float dd = sqrtf(d2);
        if (dd > 0.3f && (dx * fx + dz * fz) / dd < -0.15f) continue;   // behind the player
        if (dd < bd) { bd = dd; best = g; bdist = dd; }
    }
    st_ammo[w]--;
    st_muzzle = 4;
    st_muz_x = px + fx * 0.55f; st_muz_z = pz + fz * 0.55f;
    if (best) {
        int dmg = WPN[w].dmg;
        if (st_equip == 0) dmg = dmg * 3 / 2;
        if (w == 1) dmg = bdist < 5.0f ? dmg : (bdist < 7.5f ? dmg * 3 / 4 : dmg / 2);
        if (srnd(100) < 10) dmg *= 2;                      // occasional head shot
        best->hp -= dmg; st_hits++;
        st_fx_x = best->x; st_fx_z = best->z; st_fx_t = 5;
        if (best->hp <= 0) kill_enemy(best, d);
    }
    sfx(w == 1 ? SFX_SLAM : SFX_HIT_LT);
}

/* ---- scripted story: THE EIGHTH PRESSING ------------------------------------------------------------
 * A playable story campaign in four chapters, one for each gang. Each chapter opens with a scene at a
 * spot in the district (the story card on the bottom screen: A next page, B skip), then: kill four
 * members of the crew that holds the block, recover the talisman/ring/jewelry they took from D-Ray, and
 * take both tapes the crew kept. The whole arc uses all four gangs, all six relic pickups and all eight
 * sigil tapes. The legend is debunked in the ending card: the curse was a story used to sell bootleg dubs;
 * the crews and the killing are original fiction. State is session RAM, like the rest of the street layer. */
/* where each chapter's scene is heard */
static const float SPOT[N_DIST][2] = { { 16.0f, -4.0f }, { -22.0f, 6.0f }, { 0.0f, 22.0f }, { 0.0f, -26.0f } };
typedef struct {
    const char *turf, *gang, *spot, *start_msg, *kill_msg, *relic_msg, *done_msg;
    u8 district, relic_mask, tape_mask;
    int reward;
} ChapterDef;
static const ChapterDef CHAPTERS[N_DIST] = {
    { "SMOKEY CITY", "SMOKE CITY CREW", "SIGIL RECORDS",
      "SMOKE CITY CREW: 4 IN SMOKEY CITY.",
      "CREW BROKE. FIND THE NAIL.",
      "NAIL TAKEN. TAKE BOTH TAPES.",
      "SMOKEY CITY CLEAR. FRAYSER HOUNDS NEXT.",
      0, 0x01, 0x03, 200 },
    { "FRAYSER", "FRAYSER HOUNDS", "TAPE ROOM",
      "FRAYSER HOUNDS: 4 ON THE STRIP.",
      "HOUNDS DOWN. FIND BOTH RELICS.",
      "RELICS TAKEN. TAKE BOTH TAPES.",
      "FRAYSER CLEAR. RALEIGH SYNDICATE NEXT.",
      1, 0x12, 0x0c, 300 },
    { "RALEIGH", "RALEIGH SYNDICATE", "PAYPHONE",
      "RALEIGH SYNDICATE: 4 IN THE LOT.",
      "SYNDICATE BROKE. FIND THE COWBELL.",
      "COWBELL TAKEN. TAKE BOTH TAPES.",
      "RALEIGH CLEAR. HYDE PARK IS LAST.",
      2, 0x04, 0x30, 400 },
    { "HYDE PARK", "HYDE PARK KINGS", "RIVER END",
      "HYDE PARK KINGS: 4 AT THE WATER.",
      "KINGS DOWN. FIND BOTH RELICS.",
      "RELICS TAKEN. TAKE LAST TAPES.",
      "EIGHT TAPES. THE CURSE WAS A LEGEND.",
      3, 0x28, 0xc0, 1000 },
};
static int bit_count(int v) { int n = 0; while (v) { n += v & 1; v >>= 1; } return n; }

/* how to travel from district r toward the chapter's district: the next district on the way, and which
 * exit of r that is (Smokey City: 0 east to Frayser, 1 west to Hyde Park; Frayser: 0 west to Smokey City,
 * 1 the bus to Raleigh; Raleigh: 0 the bus to Frayser; Hyde Park: 0 north to Smokey City - town_data.h). */
static const signed char NEXT_EXIT[N_DIST][N_DIST] = {
    { 0, 0, 0, 1 }, { 0, 0, 1, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
};

/* story cards: the prologue, the four chapter scenes, the three chapter clears and the ending */
typedef struct { const char *title, *sub, *p[3]; } StoryScene;
static const StoryScene STY_PRO = { "THE EIGHTH PRESSING", "MEMPHIS SIGIL: NORTH MEMPHIS", {
    "NORTH MEMPHIS, 1997. THE PLANTS ARE SHUT AND THE RADIO WILL NOT PLAY THE BLOCK. SO THE BLOCK PRESSES ITS OWN: 4-TRACKS, AN 808, A BACKPACK OF DUBS.",
    "D-RAY IS YOUR COUSIN. HE PRESSED EIGHT TAPES THE BLOCK CALLS SIGILS - SOULS TRAPPED IN TAPE. YOU NEVER BELIEVED IT. LAST WEEK HE STOPPED ANSWERING. HIS ROOM WAS EMPTY. HIS DECK WAS STILL WARM. THE TAPE LAB BY THE CORNER STORE IS OPEN ALL NIGHT.",
    "HIS LAST NOTE: GET THE TAPES. FOUR CREWS TOOK THEM - THE SMOKE CITY CREW, THE FRAYSER HOUNDS, THE RALEIGH SYNDICATE, THE HYDE PARK KINGS. EACH CREW HAS A LEADER. TAKE THE EIGHT BACK." } };
static const StoryScene STY_INTRO[N_DIST] = {
    { "CHAPTER 1: SMOKEY CITY", "SIGIL RECORDS, SMOKEY CITY", {
      "THE SHUTTER OF SIGIL RECORDS IS UP ON JACKSON AVENUE. INSIDE, A CASSETTE DECK CLICKS AND STOPS. D-RAY'S VOICE, CALM, LIKE HE KNEW YOU WOULD COME.",
      "\"IF YOU ARE HEARING THIS, KILO AND THE SMOKE CITY CREW ALREADY BROKE IN. THEY TOOK THE FIRST TWO TAPES AND MY NAIL - THE ONE PRISED OFF A CASKET LID.\"",
      "\"KILO RUNS SMOKEY CITY, MANASSAS TO WATKINS. HE SELLS THE SCARE WITH EVERY DUB: A CURSED TAPE COSTS DOUBLE. FOUR OF THEM. PUT THEM DOWN, TAKE BACK MY NAIL AND BOTH TAPES, THEN TAKE THE ROAD EAST.\"" } },
    { "CHAPTER 2: FRAYSER", "TAPE ROOM, FRAYSER", {
      "THE TAPE ROOM IS DARK EXCEPT FOR ONE RED LAMP. A DECK SPINS BY ITSELF. D-RAY'S VOICE AGAIN, TIRED NOW.",
      "\"FRAYSER HOUNDS. TEX AND HIS MOTEL CREW. THEY KEEP MY OBSIDIAN SIGNET AND THE RED-LIGHT BAND. THE TAPES THEY TOOK ARE THE RETURN OF PSYCHO AND WANTED D.O.A.\"",
      "\"THE HOUNDS SOLD A DUB TO A BOY WHO NEVER CAME HOME. NOW THEY THINK THE TAPE DID IT, AND TEX KEEPS THE REST TO BURY THEM. FOUR HOLD THE STRIP. DROP THEM. THE BUS RIDES TO RALEIGH.\"" } },
    { "CHAPTER 3: RALEIGH", "THE PAYPHONE, RALEIGH", {
      "THE PAYPHONE IN THE RALEIGH LOT RINGS AS YOU WALK UP. NOBODY IS ON THE LINE. THEN THE SPEAKER CLICKS, AND IT IS D-RAY.",
      "\"COUNT AND THE RALEIGH SYNDICATE. THEY HOLD THE OLD LOT OFF AUSTIN PEAY. THEY TOOK THE 808 COWBELL CHARM AND TWO TAPES: THE SINGLE AND LIVIN IN A CASKET.\"",
      "\"COUNT COLLECTS OLD TAPES. HE THINKS THE EIGHT ARE A SET AND HE IS ONE SHORT. LIL GRIMM SAID IT WAS NEVER SATANISM, IT WAS SURVIVING THE STREETS. COUNT NEVER LEARNED THE DIFFERENCE. TAKE THEM OUT. THEN GO WEST TO HYDE PARK.\"" } },
    { "CHAPTER 4: HYDE PARK", "THE RIVER END, HYDE PARK", {
      "THE ROAD ENDS AT THE WATER, SOUTH OF CHELSEA. FOUR CARS. FOUR KINGS. ON THE HOOD SITS A TAPE DECK, STILL PLAYING.",
      "\"REVEREND AND THE HYDE PARK KINGS. EVIL PIMP AND KRUCIFIX KLAN MADE HORROR THEATRE OUT OF THIS CITY. REVEREND THINKS THE TAPES MAKE HIM UNTOUCHABLE. THE LAST TWO TAPES. MY TOOTH, AND THE GOLD CHAIN.\"",
      "\"THEY DO NOT. THE TAPES ARE TAPE. DROP FOUR KINGS, TAKE EVERYTHING BACK, AND MEET ME ON THE RIVER. THEN YOU DECIDE WHAT THE EIGHT ARE WORTH.\"" } },
};
static const StoryScene STY_CLR[N_DIST] = {
    { "CHAPTER 1 CLEAR", "GOIN UNDACOVA IS BACK", {
      "KILO IS DONE AND THE SMOKE CITY CREW IS BROKE. THE NAIL IS COLD IN YOUR POCKET. THE STREET HAS GONE QUIET, THE WAY IT DOES WHEN SOMEONE IS WATCHING.",
      "NEXT: FRAYSER. TAKE THE ROAD EAST OUT OF SMOKEY CITY. TEX AND THE FRAYSER HOUNDS HOLD THE STRIP.", "" } },
    { "CHAPTER 2 CLEAR", "FRAYSER IS BACK", {
      "TEX IS DONE AND THE HOUNDS ARE BROKE. THE SIGNET FITS LIKE IT WAS CUT FOR YOU. THE STREETLIGHTS ON FRAYSER FLICKER ONCE, AND STAY ON.",
      "NEXT: RALEIGH. THE BUS STOP IS AT THE SOUTH END OF FRAYSER. RIDE IT OUT TO RALEIGH.", "" } },
    { "CHAPTER 3 CLEAR", "RALEIGH IS BACK", {
      "COUNT IS DONE AND THE SYNDICATE IS BROKE. THE COWBELL CHARM RINGS ONCE AND GOES SILENT. THE SINGLE GOES BACK TO GRACE AT THE BUS STOP. HER SON'S VOICE, ONE LAST TIME.",
      "NEXT: HYDE PARK. RIDE THE BUS BACK TO FRAYSER, WALK WEST TO SMOKEY CITY, THEN TAKE THE ROAD WEST TO THE RIVER.", "" } },
    { "", "", { "", "", "" } },
};
static const StoryScene STY_END = { "EIGHT TAPES. THE CURSE WAS A LEGEND.", "THE EIGHTH PRESSING - END", {
    "EIGHT TAPES ON THE HOOD OF THE REGAL. GRACE'S SON'S SONG. SIX RELICS. THE RIVER RUNNING LOW AND SLOW. D-RAY STEPS OUT OF THE DARK, ALIVE, A DUFFEL BAG ON HIS SHOULDER.",
    "HE LAUGHS. \"IT WAS ALWAYS A STORY, COUSIN. I STARTED THE CURSE MYSELF. A CURSED TAPE COSTS DOUBLE. WHILE THE BLOCK WAS SCARED, I SOLD OUT EVERY DUB I EVER PRESSED. THE EIGHTH PRESSING WAS JUST A REPRESS.\"",
    "THIS IS HOW IT REALLY WENT. DJ PAUL AND JUICY J WERE DJS IN 1991 AND SAMPLED HALLOWEEN AND FRIDAY THE 13TH. TOMMY WRIGHT III CUT MEMPHIS MASSACRE AT FIFTEEN. LIL GRIMM SAID IT PLAIN: IT WAS NEVER SATANISM, IT WAS SURVIVING THE STREETS. THE TAPES ARE JUST TAPE. SO WHAT WILL YOU DO WITH THEM?" } };
static const StoryScene STY_BURN = { "THE TAPES BURN", "THE CURSE IS OVER", {
    "YOU STACK THE EIGHT ON THE RIVERBANK. THEY CATCH QUICK. A 4-TRACK, A BORROWED 808, A BOY'S SONG, ALL OF IT GOING UP INTO THE DARK. D-RAY WATCHES THE DUFFEL BAG, NOT THE FIRE.",
    "THE BLOCK WILL SAY YOU BROKE THE CURSE. LET THEM SAY IT. YOU KEEP THE SIX RELICS. D-RAY WILL HAVE TO SELL SOMETHING ELSE. THE STREET IS YOURS." } };
static const StoryScene STY_KEEP = { "THE EIGHT ARE YOURS", "THE MYTH LIVES", {
    "YOU PUT THE EIGHT BACK IN THE SIGIL CASE. GRACE'S SON'S SONG. THE TAPES THE BLOCK SAYS ARE SIGILS. D-RAY SHRUGS. THE BLOCK WILL COME FOR THEM, AND THE STORY WILL GROW A LITTLE EVERY TIME THEY ARE PLAYED.",
    "YOU KNOW WHAT THEY ARE. THAT IS THE DIFFERENCE. YOU START SELLING DUBS ON JACKSON AVENUE. A CURSED TAPE COSTS DOUBLE. THE BLOCK IS YOURS." } };

static int story_pages(int scene)
{
    return scene == STY_PROLOGUE ? 3 : scene == STY_CHAPTER ? 3 : scene == STY_CLEAR ? 2 : scene == STY_ENDING ? 3 : scene == STY_CHOICE ? 2 : 0;
}
static const StoryScene *story_scene(int scene, int ch)
{
    if (scene == STY_PROLOGUE) return &STY_PRO;
    if (scene == STY_ENDING) return &STY_END;
    if (scene == STY_CHOICE) return ms_end_choice == 2 ? &STY_KEEP : &STY_BURN;
    if (ch < 0 || ch >= N_DIST) ch = 0;
    return scene == STY_CLEAR ? &STY_CLR[ch] : &STY_INTRO[ch];
}
int street_story_open(void) { return ms_scene != STY_NONE; }

/* what the story wants next and where it is in the district that holds it: the spot (MS_SCENE), the nearest
 * living gang member (MS_KILL), or the nearest relic/tape still missing (MS_RELIC/MS_TAPES). When the
 * player is in another district it points at the exit that leads on toward the chapter's district. */
static int ms_target(float *tx, float *tz, int *on_exit)
{
    *on_exit = 0;
    if (ms_complete) return 0;
    int c = ms_chapter; if (c < 0 || c >= N_DIST) c = 0;
    const ChapterDef *cd = &CHAPTERS[c];
    int td = cd->district;
    if (td != st_district) {
        int ex = NEXT_EXIT[st_district][td];
        if (ex >= 0 && world_exit_pos(st_district, ex, tx, tz)) { *on_exit = 1; return 1; }
        return 0;
    }
    float bx = 0, bz = 0, best = 1e9f; int found = 0;
    if (ms_step == MS_SCENE) { bx = SPOT[c][0]; bz = SPOT[c][1]; found = 1; }
    else if (ms_step == MS_KILL) {
        for (int i = 0; i < N_ENEMY; i++) {
            Gang *g = &en[td][i]; if (!g->alive) continue;
            float dx = g->x - st_px, dz = g->z - st_pz, d2 = dx * dx + dz * dz;
            if (d2 < best) { best = d2; bx = g->x; bz = g->z; found = 1; }
        }
    } else if (ms_step == MS_RELIC || ms_step == MS_TAPES) {
        PickupList *L = &PK[td];
        int mask = ms_step == MS_RELIC ? cd->relic_mask : cd->tape_mask;
        int kind = ms_step == MS_RELIC ? PK_RELIC : PK_TAPE;
        for (int i = 0; i < L->n; i++) {
            Pickup *p = &L->p[i];
            if (p->taken || p->kind != kind || !(mask & (1 << p->arg))) continue;
            float dx = p->x - st_px, dz = p->z - st_pz, d2 = dx * dx + dz * dz;
            if (d2 < best) { best = d2; bx = p->x; bz = p->z; found = 1; }
        }
    }
    if (!found) return 0;
    *tx = bx; *tz = bz;
    return 1;
}

static void story_close(int scene, int ch)
{
    if (scene == STY_PROLOGUE) { ms_step = MS_SCENE; life_say("UNKNOWN: D-RAY DEAD. GET THE TAPES."); }
    else if (scene == STY_CHAPTER) { if (ch < 0 || ch >= N_DIST) ch = 0; ms_step = MS_KILL; life_say(CHAPTERS[ch].start_msg); }
    else if (scene == STY_CLEAR) { if (ch < 0 || ch >= N_DIST) ch = 0; life_say(CHAPTERS[ch].done_msg); }
    else if (scene == STY_CHOICE) life_say(ms_end_choice == 2 ? "THE EIGHT ARE YOURS. A CURSED TAPE COSTS DOUBLE." : "THE TAPES BURNED. THE CURSE IS OVER.");
    else if (scene == STY_ENDING) life_say("THE TAPES ARE JUST TAPE.");
    ms_msg_hold = 0;
}

/* A/START/TOUCH: next page (close on the last page). B: skip the whole card. Returns 1 while a card is up.
 * The ending card never skips past the choice: A on the last page burns the tapes, B keeps them. */
int street_story_input(u32 kd, u32 kh)
{
    static u32 hold_prev = 0;
    if (ms_scene == STY_NONE) { hold_prev = 0; return 0; }
    /* a quick tap can fall between two reads of the key word, so the held word counts as well as the down edge */
    u32 now = (kd | kh) & (KEY_A | KEY_B | KEY_START | KEY_TOUCH);
    u32 pr = now & ~hold_prev; hold_prev = now;
    int n = story_pages(ms_scene);
    if (ms_scene == STY_ENDING) {
        if (pr & KEY_A) {
            if (ms_page < n - 1) { ms_page++; sfx(SFX_UI); }
            else { ms_end_choice = 1; ms_scene = STY_CHOICE; ms_page = 0; sfx(SFX_CROWD); game_save(); }
        } else if (pr & KEY_B) {
            if (ms_page < n - 1) { ms_page = n - 1; sfx(SFX_UI); }
            else { ms_end_choice = 2; ms_scene = STY_CHOICE; ms_page = 0; sfx(SFX_CROWD); game_save(); }
        }
        return 1;
    }
    if (pr & KEY_B) ms_page = n;
    else if (pr & (KEY_A | KEY_START | KEY_TOUCH)) ms_page++;
    if (ms_page >= n) {
        int sc = ms_scene, ch = ms_scene_ch;
        ms_scene = STY_NONE; ms_page = 0;
        story_close(sc, ch);
        game_save();
        return 0;
    }
    if (pr & (KEY_A | KEY_START | KEY_TOUCH | KEY_B)) sfx(SFX_UI);
    return 1;
}

void street_story_draw(u16 *fb)
{
    int n = story_pages(ms_scene); if (n <= 0) return;
    if (ms_page >= n) ms_page = n - 1; if (ms_page < 0) ms_page = 0;
    const StoryScene *sc = story_scene(ms_scene, ms_scene_ch);
    for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(2 + y / 64, 1 + y / 110, 4 + y / 36));
    fill_rect(fb, 0, 0, 256, 39, RGB15(9, 3, 12));
    fill_rect(fb, 0, 39, 256, 41, RGB15(29, 23, 7));
    draw_text_fit(fb, font_big_bin, 128, 5, sc->title, RGB15(31, 26, 8), 244);
    draw_text_fit(fb, font_ui_bin, 128, 24, sc->sub, RGB15(24, 22, 28), 244);
    int y = 50;
    st_wrap(fb, 14, &y, 228, sc->p[ms_page], RGB15(29, 29, 31), 11, 156);
    char b[24]; snprintf(b, sizeof b, "%d/%d", ms_page + 1, n);
    draw_text(fb, font_ui_bin, 226, 166, b, RGB15(22, 23, 28));
    fill_rect(fb, 0, 178, 256, 192, RGB15(3, 3, 7));
    fill_rect(fb, 0, 178, 256, 179, RGB15(29, 23, 7));
    if (ms_scene == STY_ENDING && ms_page == n - 1) draw_text_fit(fb, font_ui_bin, 128, 182, "A: BURN THE TAPES   B: KEEP THEM", RGB15(31, 28, 12), 244);
    else if (ms_scene == STY_CHOICE && ms_page == n - 1) draw_text_fit(fb, font_ui_bin, 128, 182, "A: CLOSE", RGB15(31, 28, 12), 240);
    else draw_text_fit(fb, font_ui_bin, 128, 182, ms_page + 1 < n ? "A: NEXT   B: SKIP" : "A: CLOSE   B: SKIP", RGB15(31, 28, 12), 240);
}

static void mission_tick(void)
{
    if (ms_complete || ms_scene != STY_NONE) return;
    if (ms_msg_hold > 0) { ms_msg_hold--; return; }
    if (ms_chapter < 0 || ms_chapter >= N_DIST) ms_chapter = 0;
    const ChapterDef *c = &CHAPTERS[ms_chapter];
    if (ms_step == MS_SCENE) return;
    if (ms_step == MS_KILL) {
        if (ms_gang_kills < 4) return;
        ms_step = MS_RELIC;
        if ((st_relic_mask & c->relic_mask) != c->relic_mask) { life_say(c->kill_msg); ms_msg_hold = 120; game_save(); return; }
    }
    if (ms_step == MS_RELIC) {
        if ((st_relic_mask & c->relic_mask) != c->relic_mask) return;
        ms_step = MS_TAPES;
        if ((st_tape_mask & c->tape_mask) != c->tape_mask) { life_say(c->relic_msg); ms_msg_hold = 120; game_save(); return; }
    }
    if (ms_step == MS_TAPES) {
        if ((st_tape_mask & c->tape_mask) != c->tape_mask) return;
        ms_step = MS_DONE;
        money += c->reward;
        ms_scene_ch = ms_chapter; ms_page = 0;
        if (ms_chapter == N_DIST - 1) { ms_complete = 1; ms_scene = STY_ENDING; sfx(SFX_CROWD); game_save(); return; }
        ms_scene = STY_CLEAR; sfx(SFX_CROWD);
        ms_chapter++; ms_step = MS_SCENE; ms_gang_kills = 0;
        game_save();
        return;
    }
}

void street_objective_draw(u16 *fb)
{
    char b[64];
    int c = ms_chapter; if (c < 0 || c >= N_DIST) c = 0;
    const ChapterDef *cd = &CHAPTERS[c];
    float tx = 0, tz = 0; int on_exit = 0, has = ms_target(&tx, &tz, &on_exit);
    if (ms_complete) snprintf(b, sizeof b, ms_end_choice == 1 ? "STORY COMPLETE: THE CURSE IS OVER" : ms_end_choice == 2 ? "STORY COMPLETE: THE MYTH IS YOURS" : "STORY COMPLETE: THE BLOCK IS YOURS");
    else if (ms_step == MS_SCENE) {
        if (cd->district == st_district) snprintf(b, sizeof b, "CH%d GO TO THE %s", c + 1, cd->spot);
        else snprintf(b, sizeof b, "CH%d TRAVEL TO %s", c + 1, cd->turf);
    }
    else if (ms_step == MS_KILL) snprintf(b, sizeof b, "CH%d KILL %s %d/4", c + 1, cd->gang, ms_gang_kills > 4 ? 4 : ms_gang_kills);
    else if (ms_step == MS_RELIC) {
        if (bit_count(cd->relic_mask) > 1) snprintf(b, sizeof b, "CH%d FIND BOTH %s RELICS %d/2", c + 1, cd->turf, bit_count(st_relic_mask & cd->relic_mask));
        else {
            int ri = 0; while (ri < N_RELICS && !(cd->relic_mask & (1 << ri))) ri++;
            snprintf(b, sizeof b, "CH%d FIND THE %s", c + 1, ri < N_RELICS ? RELICS[ri].name : "RELIC");
        }
    } else snprintf(b, sizeof b, "CH%d TAKE %s TAPES %d/2", c + 1, cd->turf, bit_count(st_tape_mask & cd->tape_mask));
    int len = (int)strlen(b);
    if (has && !ms_complete && len < 34) {
        float dx = tx - st_px, dz = tz - st_pz;
        snprintf(b + len, sizeof b - len, " %dM", (int)(sqrtf(dx * dx + dz * dz) + 0.5f));
    }
    if (ms_complete) draw_text_fit(fb, font_ui_bin, 128, 171, b, RGB15(16, 30, 18), 246);
    else if (ms_step == MS_RELIC) draw_text_fit(fb, font_ui_bin, 128, 171, b, RGB15(24, 30, 12), 246);
    else draw_text_fit(fb, font_ui_bin, 128, 171, b, RGB15(31, 26, 8), 246);
    /* at the story spot: the footer becomes the prompt for the chapter scene */
    if (!ms_complete && ms_step == MS_SCENE && cd->district == st_district) {
        float dx = SPOT[c][0] - st_px, dz = SPOT[c][1] - st_pz;
        if (dx * dx + dz * dz < 2.2f * 2.2f) {
            fill_rect(fb, 0, 180, 256, 192, RGB15(2, 2, 5));
            draw_text_fit(fb, font_ui_bin, 128, 182, "A: LISTEN TO D-RAY", RGB15(31, 28, 12), 246);
        }
    }
}

static void pickups(float px, float pz, int d, int on_foot)
{
    if (d < 0 || d >= N_DIST) return;
    PickupList *L = &PK[d];
    int got = 0;
    for (int i = 0; i < L->n; i++) {
        Pickup *p = &L->p[i];
        if (p->taken) continue;
        float dx = p->x - px, dz = p->z - pz;
        if (dx * dx + dz * dz > 1.7f * 1.7f) continue;
        if (!on_foot && p->kind != PK_TAPE) continue;
        p->taken = 1; got = 1;
        if (p->kind == PK_TAPE) {
            int was_all = (st_tape_mask == 0xff);
            st_tape_mask |= 1 << p->arg;
            money += 150;
            sfx(SFX_OK);
            if (!was_all && st_tape_mask == 0xff) {
                money += 1000;
                life_say("ALL EIGHT TAPES FOUND. THE SEAL IS BROKEN.");
                sfx(SFX_CROWD);
            } else {
                char b[64]; snprintf(b, sizeof b, "SIGIL TAPE %d/8: %s", p->arg + 1, TAPES[p->arg].shortn);
                life_say(b);
            }
        } else if (p->kind == PK_RELIC) {
            st_relic_mask |= 1 << p->arg; sfx(SFX_OK);
            char b[64]; snprintf(b, sizeof b, "RELIC FOUND: %s", RELICS[p->arg].name);
            life_say(b);
        } else if (p->kind == PK_WEAPON) {
            int w = p->arg; st_have_mask |= 1 << w; st_weapon = w;
            if (w == 1) { st_ammo[1] += 10; if (st_ammo[1] > WPN[1].ammo_max) st_ammo[1] = WPN[1].ammo_max; }
            if (w == 2) { st_ammo[2] += 30; if (st_ammo[2] > WPN[2].ammo_max) st_ammo[2] = WPN[2].ammo_max; }
            sfx(SFX_COIN);
            life_say(w == 1 ? "SHOTGUN FOUND. PRESS L TO SWITCH." : "SMG FOUND. PRESS L TO SWITCH.");
        } else {
            st_ammo[0] += 12; if (st_ammo[0] > WPN[0].ammo_max) st_ammo[0] = WPN[0].ammo_max;
            if (st_have_mask & 2) { st_ammo[1] += 8; if (st_ammo[1] > WPN[1].ammo_max) st_ammo[1] = WPN[1].ammo_max; }
            if (st_have_mask & 4) { st_ammo[2] += 30; if (st_ammo[2] > WPN[2].ammo_max) st_ammo[2] = WPN[2].ammo_max; }
            sfx(SFX_COIN); life_say("AMMO PICKED UP.");
        }
    }
    if (got) game_save();
}

static void satchel_input(u32 kd, u32 kh)
{
    /* a quick tap can fall between two reads of the key word, so the held word counts as well as the down edge */
    static u32 hold_prev = 0;
    u32 now = (kd | kh) & (KEY_LEFT | KEY_RIGHT | KEY_UP | KEY_DOWN | KEY_A);
    u32 pr = now & ~hold_prev; hold_prev = now;
    if (kd & (KEY_X | KEY_B | KEY_SELECT | KEY_START)) { st_satchel = 0; hold_prev = 0; sfx(SFX_UI); return; }
    if (pr & KEY_LEFT) { st_tab = (st_tab + 2) % 3; st_sel = 0; sfx(SFX_UI); }
    if (pr & KEY_RIGHT) { st_tab = (st_tab + 1) % 3; st_sel = 0; sfx(SFX_UI); }
    if (st_tab == 2) {                                  /* LORE: 4 pages - legend, city and sound, truth, verdict */
        if (pr & (KEY_UP | KEY_DOWN)) { st_sel = (st_sel + 1) % 4; sfx(SFX_UI); }
        return;
    }
    int n = st_tab == 0 ? N_TAPES : N_RELICS;
    if (!n) return;
    if (st_sel >= n) st_sel = n - 1;
    if (pr & KEY_UP) { st_sel = (st_sel + n - 1) % n; sfx(SFX_UI); }
    if (pr & KEY_DOWN) { st_sel = (st_sel + 1) % n; sfx(SFX_UI); }
    if (st_tab == 1 && (pr & KEY_A)) {
        int old = st_equip;
        if (!(st_relic_mask & (1 << st_sel))) { life_say("YOU DO NOT HAVE THAT RELIC YET."); sfx(SFX_BELL); return; }
        st_equip = (st_equip == st_sel) ? -1 : st_sel;
        apply_equip(old);
        sfx(SFX_OK);
        game_save();
    }
}

/* ---- shops, the dice crate and the MPD (the doors and the crate are in world.c) ------------------------- */
void street_shop(int type)
{
    char b[72];
    if (type == 0) {                      /* hot food: full health */
        if (st_hp >= st_maxhp) { life_say("YOU ARE NOT HUNGRY."); sfx(SFX_BELL); return; }
        if (money < 8) { life_say("A PLATE COSTS $8."); sfx(SFX_BELL); return; }
        money -= 8; st_hp = st_maxhp; regen_t = 0;
        life_say("HOT PLATE. HP FULL."); sfx(SFX_COIN); game_save();
    } else if (type == 1) {               /* barber: the next look and a little health */
        if (money < 15) { life_say("A FADE COSTS $15."); sfx(SFX_BELL); return; }
        money -= 15; st_style = (st_style + 1) % 3;
        if (st_hp < st_maxhp) { st_hp += 25; if (st_hp > st_maxhp) st_hp = st_maxhp; }
        life_say("FRESH FADE. NEW LOOK."); sfx(SFX_COIN); game_save();
    } else if (type == 2) {               /* pawn and gold: ammo for every gun owned */
        int need = 0;
        for (int w = 0; w < N_WEAP; w++) if ((st_have_mask & (1 << w)) && st_ammo[w] < WPN[w].ammo_max) need = 1;
        if (!need) { life_say("AMMO IS FULL."); sfx(SFX_BELL); return; }
        if (money < 20) { life_say("AN AMMO BOX COSTS $20."); sfx(SFX_BELL); return; }
        money -= 20;
        st_ammo[0] = WPN[0].ammo_max;
        if (st_have_mask & 2) st_ammo[1] = WPN[1].ammo_max;
        if (st_have_mask & 4) st_ammo[2] = WPN[2].ammo_max;
        life_say("AMMO RESTOCKED."); sfx(SFX_COIN); game_save();
    } else {                              /* tape shop: press a $15 dub and sell it on the block */
        if (money < 15) { life_say("A DUB COSTS $15."); sfx(SFX_BELL); return; }
        money -= 15;
        int r = srnd(46);
        money += r;
        if (r >= 30) { snprintf(b, sizeof b, "SOLD YOUR DUB: $%d. PROFIT.", r); sfx(SFX_COIN); }
        else if (r >= 15) { snprintf(b, sizeof b, "SOLD YOUR DUB: $%d. BROKE EVEN.", r); sfx(SFX_UI); }
        else { snprintf(b, sizeof b, "SOLD YOUR DUB: $%d. THE BLOCK WINS.", r); sfx(SFX_BELL); }
        life_say(b); game_save();
    }
}

/* the dice crate by Dee-Dee in Smokey City: five a point, two bones. 7 or 11 pays $12, doubles pay $20. */
void street_dice(void)
{
    char b[64];
    if (money < 5) { life_say("FIVE A POINT. COME BACK WITH $5."); sfx(SFX_BELL); return; }
    money -= 5;
    int a = 1 + srnd(6), c = 1 + srnd(6), s = a + c;
    int win = a == c ? 20 : (s == 7 || s == 11) ? 12 : 0;
    if (win) {
        money += win;
        if (st_dice_wins < 255) st_dice_wins++;
        snprintf(b, sizeof b, "ROLLED %d. YOU WIN $%d.", s, win); sfx(SFX_COIN);
    } else { snprintf(b, sizeof b, "ROLLED %d. THE CRATE WINS.", s); sfx(SFX_BELL); }
    life_say(b); game_save();
}

/* the MPD patrol car stops you when the heat is up: two or more stars costs $25 and the heat is off. */
int street_cop_stop(void)
{
    if (st_heat < 2) return 0;
    st_heat = 0; st_heat_cd = 1500;
    if (money >= 25) { money -= 25; life_say("MPD RAN YOUR NAME. $25 FINE. HEAT OFF."); }
    else { life_say("MPD TOLD YOU TO MOVE ALONG. HEAT OFF."); }
    st_busted++; card_kind = 2; card_t = 130;
    sfx(SFX_BELL); game_save();
    return 1;
}
int street_state_dice_wins(void) { return st_dice_wins; }
int street_heat(void) { return st_heat; }

static void cycle_weapon(void)
{
    for (int k = 1; k <= N_WEAP; k++) {
        int w = (st_weapon + k) % N_WEAP;
        if (st_have_mask & (1 << w)) { st_weapon = w; sfx(SFX_UI); return; }
    }
}

void street_update(u32 kd, u32 kh, float *px, float *pz, float *pyaw, int d, int can_act, int in_car,
                   int (*blocked)(float, float))
{
    if (d < 0 || d >= N_DIST) d = 0;
    st_district = d; st_px = *px; st_pz = *pz; st_pyaw = *pyaw;
    if (card_t > 0) card_t--;               /* the WASTED / BUSTED card is a banner over the bottom screen, play goes on */
    if (st_satchel) { satchel_input(kd, kh); return; }
    if (!ms_started) { ms_started = 1; ms_scene = STY_PROLOGUE; ms_scene_ch = 0; ms_page = 0; }   /* the story card opens on the first frame */
    if (can_act && !in_car) {
        if (kd & (KEY_X | KEY_SELECT)) { st_satchel = 1; st_tab = 0; st_sel = 0; sfx(SFX_UI); return; }
        if (kd & KEY_L) cycle_weapon();                       /* L: change weapon, GTA style */
        if (((kh & KEY_R) || (kd & KEY_Y)) && shoot_cd <= 0) street_fire(*px, *pz, *pyaw, d);   /* R: fire (hold for auto) */
    }
    if (shoot_cd > 0) shoot_cd--;
    if (st_fx_t > 0) st_fx_t--;
    if (st_muzzle > 0) st_muzzle--;
    if (--st_heat_cd <= 0) { st_heat_cd = 1500; if (st_heat > 0) st_heat--; }

    /* health regen: slow by default, fast with the Wolf River Tooth */
    regen_t++;
    if (st_hp < st_maxhp) {
        int need = (st_equip == 3) ? 120 : 420;
        int every = (st_equip == 3) ? 12 : 60;
        if (regen_t > need && ++regen_acc >= every) { regen_acc = 0; st_hp++; }
    } else regen_acc = 0;

    /* at the chapter's story spot: A opens the chapter scene */
    if (can_act && !in_car && ms_step == MS_SCENE && ms_chapter >= 0 && ms_chapter < N_DIST) {
        float sdx = SPOT[ms_chapter][0] - *px, sdz = SPOT[ms_chapter][1] - *pz;
        if (sdx * sdx + sdz * sdz < 2.2f * 2.2f && (kd & KEY_A)) {
            ms_scene = STY_CHAPTER; ms_scene_ch = ms_chapter; ms_page = 0; sfx(SFX_UI);
            return;
        }
    }
    if (can_act && !in_car) pickups(*px, *pz, d, 1);
    mission_tick();

    /* gang AI */
    for (int i = 0; i < N_ENEMY; i++) {
        Gang *g = &en[d][i];
        if (!g->alive) {
            g->dead_t++;
            if (g->dead_t > 1200) {                      // respawn at their corner when the player is away
                float dx = g->hx - *px, dz = g->hz - *pz;
                if (dx * dx + dz * dz > 64.0f) {
                    g->x = g->hx; g->z = g->hz; g->hp = g->maxhp; g->alive = 1; g->dead_t = 0; g->cd = 60;
                }
            }
            continue;
        }
        float dx = *px - g->x, dz = *pz - g->z;
        float dist = sqrtf(dx * dx + dz * dz);
        if (!can_act || in_car) { g->speed = 0; continue; }
        g->yaw = atan2f(dx, dz) * 57.3f;
        g->speed = 0;
        if (dist < 16.0f) {
            float nx = g->x, nz = g->z;
            if (dist > 4.6f) {
                float sp = g->leader ? 0.036f : 0.032f;
                nx += dx / dist * sp; nz += dz / dist * sp; g->speed = sp;
            } else if (dist < 2.6f) {
                nx -= dx / dist * 0.025f; nz -= dz / dist * 0.025f; g->speed = 0.02f;
            } else {
                nx += -dz / dist * 0.018f * ((i & 1) ? 1.0f : -1.0f); nz += dx / dist * 0.018f * ((i & 1) ? 1.0f : -1.0f); g->speed = 0.015f;
            }
            if (g->speed > 0.001f) g->walk += g->speed * 9.0f;
            if (!blocked || !blocked(nx, nz)) { g->x = nx; g->z = nz; }
            if (--g->cd <= 0) {
                g->cd = 45 + srnd(45) - st_heat * 4; if (g->cd < 18) g->cd = 18;
                if (dist < 1.8f) {
                    int dmg = 8; if (st_equip == 5) dmg = dmg * 65 / 100;
                    st_hp -= dmg; regen_t = 0;
                    sfx(SFX_HIT);
                    if (st_hp <= 0) { wasted(px, pz, pyaw); return; }
                } else if (dist < 12.5f) {
                    int chance = (int)(40.0f - dist * 2.0f) - (st_equip == 5 ? 12 : 0) - (g->leader ? 0 : 4);
                    if (chance < 8) chance = 8;
                    if (srnd(100) < chance) {
                        int dmg = 4 + srnd(5) + (g->leader ? 2 : 0);
                        if (st_equip == 5) dmg = dmg * 65 / 100;
                        if (dmg < 1) dmg = 1;
                        st_hp -= dmg; regen_t = 0;
                        sfx(SFX_HIT_LT);
                        if (st_hp <= 0) { wasted(px, pz, pyaw); return; }
                    }
                }
            }
        } else {
            /* drift back toward the corner they hold */
            float hx = g->hx - g->x, hz = g->hz - g->z, hd = sqrtf(hx * hx + hz * hz);
            if (hd > 0.6f) { g->x += hx / hd * 0.014f; g->z += hz / hd * 0.014f; g->walk += 0.12f; g->speed = 0.014f; }
        }
    }
}

/* ---- the WASTED / BUSTED card and the chapter spots (world.c draws candles on the spots) ---- */
int street_overlay(void) { return card_t > 0; }
int street_spot_pos(int d, float *x, float *z)
{
    if (d < 0 || d >= N_DIST) return 0;
    *x = SPOT[d][0]; *z = SPOT[d][1];
    return 1;
}
void street_overlay_draw(u16 *fb)
{
    if (card_t <= 0) return;
    if (card_t > 146) { fill_rect(fb, 0, 0, 256, 192, RGB15(31, 31, 31)); return; }   /* white flash in */
    int wz = card_kind == 1;
    for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, wz ? RGB15(8 + y / 64, 2, 3 + y / 96) : RGB15(2, 3 + y / 80, 8 + y / 40));
    for (int i = 0; i < 9; i++) { int y = (int)((frame * 31 + i * 47) % 176) + 6; fill_rect(fb, 0, y, 256, y + 1, RGB15(10, 8, 12)); }   /* VHS tracking bars */
    fill_rect(fb, 0, 26, 256, 28, RGB15(29, 23, 7));
    fill_rect(fb, 0, 132, 256, 134, RGB15(29, 23, 7));
    draw_text(fb, font_ui_bin, 8, 8, "PLAY >", RGB15(31, 10, 12));
    draw_text(fb, font_ui_bin, 196, 8, "SP 00:00", RGB15(20, 21, 27));
    draw_text_c(fb, font_ui_bin, 128, 36, "SIGIL TAPE - NORTH MEMPHIS", RGB15(31, 26, 8));
    draw_text_c(fb, font_big_bin, 129, 61, wz ? "WASTED" : "BUSTED", RGB15(0, 0, 0));
    draw_text_c(fb, font_big_bin, 128, 60, wz ? "WASTED" : "BUSTED", wz ? RGB15(31, 5, 7) : RGB15(10, 20, 31));
    fill_rect(fb, 78, 82, 178, 83, RGB15(29, 23, 7));
    draw_text_c(fb, font_ui_bin, 128, 94, wz ? "THE BLOCK TAKES $50" : "MPD RAN YOUR NAME. $25 FINE.", RGB15(31, 31, 31));
    draw_text_c(fb, font_ui_bin, 128, 110, wz ? "YOU WAKE UP AT THE CORNER" : "HEAT OFF. KEEP CLEAN.", RGB15(22, 23, 28));
    fill_rect(fb, 0, 168, 256, 192, RGB15(2, 2, 5));
    fill_rect(fb, 0, 168, 256, 169, RGB15(29, 23, 7));
    draw_text_c(fb, font_ui_bin, 128, 176, "NORTH MEMPHIS 1997", RGB15(20, 21, 27));
}

/* ---- 3D: pickups, gang members, muzzle/impact flashes */
static void enemy_pose(Pose *p, float walk, float speed, int down)
{
    memset(p, 0, sizeof *p);
    if (down) {
        p->py = -MAT_Y - 0.72f;
        p->sh[0] = p->sh[1] = 150; p->roll[0] = p->roll[1] = 20; p->el[0] = p->el[1] = 8;
        p->kn[0] = p->kn[1] = 4; p->head = 12;
        return;
    }
    float s = sinf(walk), amp = speed > 0.001f ? 1.0f : 0.0f;
    p->sh[0] = 8 - 22 * s * amp; p->sh[1] = 8 + 22 * s * amp;
    p->roll[0] = p->roll[1] = 10; p->el[0] = p->el[1] = 14;
    p->hip[0] = 24 * s * amp; p->hip[1] = -24 * s * amp;
    p->kn[0] = (s < 0 ? -s * 34 : 4) * amp + 3; p->kn[1] = (s > 0 ? s * 34 : 4) * amp + 3;
    p->hroll[0] = p->hroll[1] = 4;
    p->torso = sinf(frame * 0.06f) * 1.2f;
    p->py = -MAT_Y - fabsf(s) * 0.03f * amp + sinf(frame * 0.06f) * 0.006f;
}

static int in_view2(float dx, float dz, float scy, float ccy, float margin)
{
    float depth = dx * scy + dz * ccy;
    float side = dx * ccy - dz * scy;
    if (depth < -margin) return 0;
    if (depth < 1.5f) return fabsf(side) < 3.0f + margin;
    return fabsf(side) < depth * 0.9f + margin;
}

void street_draw_world(float px, float pz, float camx, float camz, float scy, float ccy)
{
    int d = st_district;
    if (d < 0 || d >= N_DIST) return;
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(26));
    glBindTexture(0, 0);

    /* blood pools left under the bodies of the fallen */
    for (int i = 0; i < blood_n; i++) {
        float dx = blood_x[i] - camx, dz = blood_z[i] - camz;
        if (dx * dx + dz * dz > 400.0f || !in_view2(dx, dz, scy, ccy, 2.0f)) continue;
        glPushMatrix();
        glTranslatef(blood_x[i] * SC, 0, blood_z[i] * SC);
        glBindTexture(0, 0);
        glPolyFmt(POLY_ALPHA(22) | POLY_CULL_NONE | POLY_ID(24));
        BEGIN(GL_QUADS);
        C(150, 8, 14);
        float r = 0.50f + (i % 3) * 0.14f;
        V(-r, 0.03f, -r * 0.7f); V(r, 0.03f, -r * 0.7f); V(r, 0.03f, r * 0.7f); V(-r, 0.03f, r * 0.7f);
        END();
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(26));
        glPopMatrix(1);
    }

    /* pickups: cassette tapes, relics, weapons and ammo, floating and turning */
    PickupList *L = &PK[d];
    for (int i = 0; i < L->n; i++) {
        Pickup *p = &L->p[i];
        if (p->taken) continue;
        float dx = p->x - camx, dz = p->z - camz;
        if (dx * dx + dz * dz > 900.0f || !in_view2(dx, dz, scy, ccy, 2.0f)) continue;
        glPushMatrix();
        glTranslatef(p->x * SC, 0, p->z * SC);
        float hover = 0.55f + sinf(frame * 0.08f + i * 1.3f) * 0.08f;
        glTranslatef(0, hover * SC * 4.0f, 0);
        glRotateY(frame * 1.8f + i * 41.0f);
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(27 + (i & 3)));
        if (p->kind == PK_TAPE) {
            box(-0.23f, -0.07f, -0.14f, 0.23f, 0.07f, 0.14f, 190, 42, 62);
            box(-0.16f, 0.071f, -0.09f, 0.16f, 0.076f, 0.09f, 238, 210, 150);
            box(-0.05f, -0.09f, -0.06f, 0.05f, -0.07f, 0.06f, 30, 30, 34);
        } else if (p->kind == PK_RELIC) {
            u8 k = RELICS[p->arg].kind[0];
            int r = k == 'R' ? 210 : k == 'J' ? 238 : 180;
            int g = k == 'R' ? 42 : k == 'J' ? 198 : 160;
            int b = k == 'R' ? 52 : k == 'J' ? 58 : 232;
            box(-0.11f, -0.10f, -0.11f, 0.11f, 0.12f, 0.11f, r, g, b);
            box(-0.06f, 0.12f, -0.06f, 0.06f, 0.18f, 0.06f, 244, 208, 64);
        } else if (p->kind == PK_WEAPON) {
            box(-0.30f, -0.05f, -0.07f, 0.30f, 0.09f, 0.07f, 54, 56, 66);
            box(-0.30f, -0.05f, -0.04f, -0.10f, 0.05f, 0.04f, 148, 108, 54);
        } else {
            box(-0.16f, -0.10f, -0.12f, 0.16f, 0.12f, 0.12f, 46, 122, 58);
            box(-0.17f, 0.04f, -0.13f, 0.17f, 0.065f, 0.13f, 232, 206, 90);
        }
        glPopMatrix(1);
    }

    /* gang members (out to ~22 m, like the town's people) and the bodies for a second after a kill */
    for (int i = 0; i < N_ENEMY; i++) {
        Gang *g = &en[d][i];
        int down = 0;
        if (!g->alive) {
            if (g->dead_t > 1000) continue;            /* the body stays on the block for a while */
            down = 1;
        }
        float dx = g->x - camx, dz = g->z - camz;
        if (dx * dx + dz * dz > 484.0f || !in_view2(dx, dz, scy, ccy, 1.5f)) continue;
        float ddx = g->x - px, ddz = g->z - pz, dd2 = ddx * ddx + ddz * ddz;
        if (dd2 < 0.04f) continue;
        Pose gp;
        if (down) enemy_pose(&gp, 0, 0, 1);
        else enemy_pose(&gp, g->walk, g->speed, 0);
        wr_lod = dd2 > 64.0f ? 2 : 1;
        draw_wrestler(&glook[d], g->x, g->z, g->yaw, &gp, 18 + (i & 7));
        wr_lod = 0;
    }

    /* story waypoint: a gold pillar of light on whatever the story wants next (a spot, a gang member,
     * a relic or tape, or the road out of the district) */
    {
        float tx = 0, tz = 0; int on_exit = 0;
        if (ms_target(&tx, &tz, &on_exit)) {
            glPushMatrix();
            glTranslatef(tx * SC, 0, tz * SC);
            glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(31));
            box(-0.05f, 0.0f, -0.05f, 0.05f, 0.92f, 0.05f, 255, 210, 60);
            box(-0.17f, 0.30f, -0.17f, 0.17f, 0.40f, 0.17f, 255, 236, 140);
            glPopMatrix(1);
            glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(26));
        }
    }

    /* muzzle flash and impact spark */
    if (st_muzzle > 0) {
        glPushMatrix();
        glTranslatef(st_muz_x * SC, 0, st_muz_z * SC);
        glTranslatef(0, 1.2f, 0);
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(30));
        box(-0.07f, -0.07f, -0.07f, 0.07f, 0.07f, 0.07f, 254, 232, 140);
        glPopMatrix(1);
    }
    if (st_fx_t > 0) {
        glPushMatrix();
        glTranslatef(st_fx_x * SC, 0, st_fx_z * SC);
        glTranslatef(0, 1.15f * SC * 4.0f, 0);
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(31));
        box(-0.10f, -0.10f, -0.10f, 0.10f, 0.10f, 0.10f, 250, 36, 34);
        glPopMatrix(1);
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(26));
    }
}

/* ---- bottom screen */
void street_map_draw(u16 *fb, int d)
{
    if (d < 0 || d >= N_DIST) return;
    PickupList *L = &PK[d];
    for (int i = 0; i < L->n; i++) {
        Pickup *p = &L->p[i];
        if (p->taken) continue;
        int x = 128 + (int)(p->x * 2.6f), y = 96 + (int)(p->z * 1.6f);
        u16 col = p->kind == PK_TAPE ? RGB15(31, 8, 24) : p->kind == PK_RELIC ? RGB15(24, 31, 10) : p->kind == PK_WEAPON ? RGB15(10, 22, 31) : RGB15(22, 22, 26);
        fill_rect(fb, x - 1, y - 1, x + 2, y + 2, col);
        if (p->kind == PK_TAPE) fill_rect(fb, x, y, x + 1, y + 1, RGB15(31, 31, 20));
    }
    for (int i = 0; i < N_ENEMY; i++) {
        Gang *g = &en[d][i];
        if (!g->alive) continue;
        int x = 128 + (int)(g->x * 2.6f), y = 96 + (int)(g->z * 1.6f);
        fill_rect(fb, x - 1, y - 1, x + 1, y + 1, g->leader ? RGB15(31, 26, 8) : RGB15(31, 6, 6));
    }
    /* the story waypoint on the map: a flashing gold marker */
    {
        float tx = 0, tz = 0; int on_exit = 0;
        if (d == st_district && ms_target(&tx, &tz, &on_exit)) {
            int x = 128 + (int)(tx * 2.6f), y = 96 + (int)(tz * 1.6f);
            if (x < 8) x = 8; if (x > 248) x = 248; if (y < 44) y = 44; if (y > 150) y = 150;
            u16 col = ((frame >> 5) & 1) ? RGB15(31, 30, 18) : RGB15(31, 18, 4);
            fill_rect(fb, x - 3, y - 1, x + 4, y, col); fill_rect(fb, x - 3, y + 1, x + 4, y + 2, col);
            fill_rect(fb, x - 1, y - 3, x, y + 4, col); fill_rect(fb, x + 1, y - 3, x + 2, y + 4, col);
        }
    }
}

/* a 9x9 five-point star for the GTA wanted row: gold when lit, a dark outline when not */
static void wanted_star(u16 *fb, int x, int y, int lit)
{
    static const u16 ROW[9] = { 0x010, 0x010, 0x038, 0x1FF, 0x0FE, 0x07C, 0x06C, 0x0C6, 0x082 };
    u16 col = lit ? RGB15(31, 26, 8) : RGB15(11, 11, 16);
    for (int r = 0; r < 9; r++)
        for (int c = 0; c < 9; c++)
            if (ROW[r] & (1 << (8 - c))) fb[(y + r) * 256 + x + c] = col | BIT(15);
}

void street_hud_draw(u16 *fb, int d)
{
    if (d < 0 || d >= N_DIST) return;
    char b[32];
    /* second line of the phone header: never covers the map or the pickups on it */
    snprintf(b, sizeof b, "HP %d", st_hp);
    draw_text(fb, font_ui_bin, 6, 11, b, st_hp < 35 ? RGB15(31, 8, 8) : RGB15(31, 31, 31));
    fill_rect(fb, 42, 12, 96, 17, RGB15(10, 10, 14));
    int w = st_maxhp > 0 ? st_hp * 52 / st_maxhp : 0; if (w < 0) w = 0; if (w > 52) w = 52;
    if (w) fill_rect(fb, 42, 12, 42 + w, 17, st_hp < 35 ? RGB15(30, 8, 8) : (st_hp < 65 ? RGB15(30, 22, 6) : RGB15(10, 28, 14)));
    int wa = st_weapon; if (wa < 0 || wa >= N_WEAP) wa = 0;
    snprintf(b, sizeof b, "%s %d", WSHORT[wa], st_ammo[wa]);
    draw_text(fb, font_ui_bin, 100, 11, b, st_ammo[wa] > 0 ? RGB15(31, 26, 8) : RGB15(31, 8, 8));
    int nt = 0; for (int i = 0; i < N_TAPES; i++) if (st_tape_mask & (1 << i)) nt++;
    snprintf(b, sizeof b, "TAPES %d/8", nt);
    draw_text(fb, font_ui_bin, 146, 11, b, RGB15(24, 25, 31));
    for (int i = 0; i < 5; i++) wanted_star(fb, 198 + i * 10, 11, i < st_heat);
    if (st_equip >= 0) fill_rect(fb, 243, 11, 248, 19, RGB15(31, 26, 8));
    (void)GANGS;
}

static void satchel_tapes(u16 *fb)
{
    int y = 43;
    for (int i = 0; i < N_TAPES; i++) {
        int got = (st_tape_mask & (1 << i)) != 0;
        if (i == st_sel) fill_rect(fb, 6, y - 1, 250, y + 9, RGB15(20, 16, 4));
        char b[64];
        snprintf(b, sizeof b, "[%c] %d %s", got ? 'X' : ' ', i + 1, TAPES[i].name);
        draw_text_fit(fb, font_ui_bin, 128, y, b, i == st_sel ? RGB15(31, 28, 12) : (got ? RGB15(31, 31, 31) : RGB15(15, 16, 22)), 240);
        y += 10;
    }
    fill_rect(fb, 6, 124, 250, 175, RGB15(1, 1, 3));
    fill_rect(fb, 6, 124, 250, 125, RGB15(29, 23, 7));
    int ty = 127;
    int got = (st_tape_mask & (1 << st_sel)) != 0;
    if (got) {
        char b[56];
        st_wrap(fb, 10, &ty, 236, TAPES[st_sel].legend, RGB15(31, 28, 12), 9, 168);
        snprintf(b, sizeof b, "TRACK: %s", TAPES[st_sel].track);
        st_wrap(fb, 10, &ty, 236, b, RGB15(20, 31, 24), 9, 168);
        st_wrap(fb, 10, &ty, 236, TAPES[st_sel].truth, RGB15(24, 25, 31), 9, 168);
    } else {
        char b[80];
        snprintf(b, sizeof b, "NOT FOUND. SEARCH %s.", TAPES[st_sel].where);
        st_wrap(fb, 10, &ty, 236, b, RGB15(31, 14, 20), 9, 168);
        st_wrap(fb, 10, &ty, 236, "TAPES ARE THE PINK BLIPS ON THE PHONE MAP.", RGB15(22, 23, 28), 9, 168);
    }
}

static void satchel_relics(u16 *fb)
{
    int y = 44;
    for (int i = 0; i < N_RELICS; i++) {
        int got = (st_relic_mask & (1 << i)) != 0;
        if (i == st_sel) fill_rect(fb, 6, y - 1, 250, y + 11, RGB15(20, 16, 4));
        char b[64];
        snprintf(b, sizeof b, "[%c] %-16s %s%s", got ? 'X' : ' ', RELICS[i].name, RELICS[i].kind, st_equip == i ? " *" : "");
        draw_text_fit(fb, font_ui_bin, 128, y, b, i == st_sel ? RGB15(31, 28, 12) : (got ? RGB15(31, 31, 31) : RGB15(15, 16, 22)), 240);
        y += 13;
    }
    fill_rect(fb, 6, 132, 250, 175, RGB15(1, 1, 3));
    fill_rect(fb, 6, 132, 250, 133, RGB15(29, 23, 7));
    int ty = 135;
    int got = (st_relic_mask & (1 << st_sel)) != 0;
    char b[96];
    if (got) {
        snprintf(b, sizeof b, "%s  %s  %s", RELICS[st_sel].name, RELICS[st_sel].kind, st_equip == st_sel ? "EQUIPPED" : "A: EQUIP");
        st_wrap(fb, 10, &ty, 236, b, RGB15(31, 26, 8), 10, 170);
        st_wrap(fb, 10, &ty, 236, RELICS[st_sel].effect, RGB15(18, 30, 18), 10, 170);
        st_wrap(fb, 10, &ty, 236, RELICS[st_sel].desc, RGB15(24, 25, 31), 10, 170);
    } else {
        snprintf(b, sizeof b, "NOT FOUND. SEARCH %s.", RELICS[st_sel].where);
        st_wrap(fb, 10, &ty, 236, b, RGB15(31, 14, 20), 10, 170);
        st_wrap(fb, 10, &ty, 236, "RELICS ARE THE GREEN BLIPS ON THE PHONE MAP.", RGB15(22, 23, 28), 10, 170);
    }
}

static void satchel_lore(u16 *fb)
{
    int y = 44;
    if (st_sel == 0) {
        st_wrap(fb, 10, &y, 236,
                "2017 4CHAN CHART: EIGHT 90S MEMPHIS TAPES, SAID TO BE CHARGED BY MURDER.",
                RGB15(31, 28, 12), 9, 150);
        y += 2;
        st_wrap(fb, 10, &y, 236,
                "THE RECIPE: KILL. RECORD. SAMPLE. RAP. PRESS. SELL. THEY LISTEN. IT CHARGES. PROFIT.",
                RGB15(29, 20, 10), 9, 150);
        y += 2;
        st_wrap(fb, 10, &y, 236,
                "FOUR CORNERS: TOMMY WRIGHT'S SPOT. PYRAMID 1991: A CRYSTAL SKULL?",
                RGB15(31, 14, 20), 9, 150);
        y += 2;
        st_wrap(fb, 10, &y, 236,
                "ALSO NAMED: KOOPSTA KNICCA, DEMONS TAKING OVER ME, DJ FELA.",
                RGB15(22, 23, 28), 9, 150);
    } else if (st_sel == 1) {
        st_wrap(fb, 10, &y, 236,
                "4-TRACK, DR BEAT, RADIO SHACK MIC. THE HISS IS THE SOUND.",
                RGB15(31, 28, 12), 9, 150);
        y += 2;
        st_wrap(fb, 10, &y, 236,
                "TOMMY WRIGHT III: THE BRAINS OF THE MEMPHIS SOUND.",
                RGB15(29, 20, 10), 9, 150);
        y += 2;
        st_wrap(fb, 10, &y, 236,
                "90S MEMPHIS: POVERTY, MURDER, MLK. WEST MEMPHIS 3.",
                RGB15(31, 14, 20), 9, 150);
        y += 2;
        st_wrap(fb, 10, &y, 236,
                "36 MAFIA WORE SATAN AS SHOCK. DJ PAUL: IT WAS A METAPHOR.",
                RGB15(24, 31, 24), 9, 150);
        y += 2;
        st_wrap(fb, 10, &y, 236,
                "KOOPSTA KNICCA: ROBED RICH MEN AT THE RIVERSIDE SHOOT.",
                RGB15(24, 25, 31), 9, 150);
    } else if (st_sel == 2) {
        st_wrap(fb, 10, &y, 236,
                "NO TAPE WAS HAUNTED. THE SCARE WAS A LOOK AND A SHOCK.",
                RGB15(31, 28, 12), 9, 150);
        y += 2;
        st_wrap(fb, 10, &y, 236,
                "MEMPHIS WAS A MURDER CAPITAL. HORRORCORE MADE FEAR INTO MUSIC.",
                RGB15(29, 20, 10), 9, 150);
        y += 2;
        st_wrap(fb, 10, &y, 236,
                "LIL GRIMM: 'MUSIC FOR THE HOOD, TO HEAL OUR SELVES.'",
                RGB15(24, 31, 24), 9, 150);
        y += 2;
        st_wrap(fb, 10, &y, 236,
                "4CHAN: 'NONE WERE INTO IT. THEY JUST LIKED THE AESTHETIC.'",
                RGB15(24, 25, 31), 9, 150);
        y += 2;
        st_wrap(fb, 10, &y, 236,
                "A.V. CLUB: WE CALL THE UNFAMILIAR SUPERNATURAL.",
                RGB15(24, 25, 31), 9, 150);
    } else {
        st_wrap(fb, 10, &y, 236,
                "THE SIGIL IS AN OBLIVION SOUL GEM JOKE ON 4CHAN, 2017.",
                RGB15(31, 28, 12), 9, 150);
        y += 2;
        st_wrap(fb, 10, &y, 236,
                "IT STUCK: HYPNOTIC LOOPS AND HORROR SAMPLES FEEL HAUNTED.",
                RGB15(29, 20, 10), 9, 150);
        y += 2;
        st_wrap(fb, 10, &y, 236,
                "CRUNCHY BLACK: 'JUICY J AND PAUL DO NOT WORSHIP SATAN.'",
                RGB15(24, 31, 24), 9, 150);
        y += 2;
        st_wrap(fb, 10, &y, 236,
                "HE SAYS HE TRADED FAME FOR GLORIFYING SATAN.",
                RGB15(24, 25, 31), 9, 150);
        y += 2;
        st_wrap(fb, 10, &y, 236,
                "A MODERN LEGEND. ALL CONSPIRACIES ARE 40% TRUE.",
                RGB15(24, 25, 31), 9, 150);
    }
    char b[40]; snprintf(b, sizeof b, "TAPE LAB SAMPLES: %d/4", st_samples > 4 ? 4 : st_samples);
    draw_text(fb, font_ui_bin, 10, 156, b, RGB15(22, 31, 26));
    snprintf(b, sizeof b, "DICE WINS: %d", st_dice_wins);
    draw_text(fb, font_ui_bin, 10, 166, b, RGB15(31, 26, 8));
}

void street_satchel_draw(u16 *fb)
{
    for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(2 + y / 64, 2 + y / 96, 5 + y / 40));
    fill_rect(fb, 0, 0, 256, 24, RGB15(9, 3, 10)); fill_rect(fb, 0, 24, 256, 26, RGB15(29, 23, 7));
    draw_text(fb, font_big_bin, 10, 4, "SIGIL CASE", RGB15(31, 26, 8));
    char b[24]; sprintf(b, "$%d", money);
    draw_text(fb, font_ui_bin, 250 - text_width(font_ui_bin, b), 6, b, RGB15(31, 26, 8));
    int nt = 0, nr = 0;
    for (int i = 0; i < N_TAPES; i++) if (st_tape_mask & (1 << i)) nt++;
    for (int i = 0; i < N_RELICS; i++) if (st_relic_mask & (1 << i)) nr++;
    static const char *const TABS[3] = { "TAPES", "RELICS", "LORE" };
    char tb[20];
    for (int i = 0; i < 3; i++) {
        int x = 10 + i * 82;
        if (i == 0) snprintf(tb, sizeof tb, "TAPES %d/8", nt);
        else if (i == 1) snprintf(tb, sizeof tb, "RELICS %d/6", nr);
        else if (st_tab == 2) snprintf(tb, sizeof tb, "LORE %d/4", (st_sel & 3) + 1);
        else snprintf(tb, sizeof tb, "%s", TABS[i]);
        if (i == st_tab) fill_rect(fb, x - 4, 29, x + 72, 41, RGB15(24, 12, 4));
        draw_text(fb, font_ui_bin, x, 31, tb, i == st_tab ? RGB15(31, 31, 31) : RGB15(20, 21, 27));
    }
    fill_rect(fb, 0, 176, 256, 192, RGB15(3, 3, 7)); fill_rect(fb, 0, 176, 256, 177, RGB15(29, 23, 7));
    if (st_tab == 0) satchel_tapes(fb);
    else if (st_tab == 1) satchel_relics(fb);
    else satchel_lore(fb);
    draw_text_fit(fb, font_ui_bin, 128, 180, "X/B:CLOSE LEFT/RIGHT:TAB UP/DOWN:PICK A:EQUIP", RGB15(20, 21, 27), 244);
}
