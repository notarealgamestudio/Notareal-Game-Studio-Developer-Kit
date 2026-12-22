// Memphis Sigil: The Hollow - street campaign layer.
//   GTA-style slice on the 3D open world: four original street gangs hold the four districts, guns with
//   ammo and auto-aim, six occult talismans / rings / jewelry with equip effects, and the eight Memphis
//   Rap Sigils tapes as collectible lore artifacts. The urban legend (July 2017 /x/ thread: eight 1990s
//   Memphis horrorcore cassettes trap murder victims' souls) is told as a legend and debunked in the
//   satchel's LORE page: cheap 4-tracks, worn cassettes and a TR-808, horrorcore as metaphor.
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
/* scripted story mission state (see ChapterDef below) */
int ms_chapter = 0, ms_step = 0, ms_gang_kills = 0, ms_complete = 0;
static int ms_started = 0, ms_msg_hold = 0;
float st_px = 0, st_pz = 0;
int st_fx_t = 0, st_muzzle = 0;
static float st_fx_x, st_fx_z, st_muz_x, st_muz_z;
static int shoot_cd, regen_t, regen_acc;

typedef struct { const char *name, *shortn, *legend, *truth, *where; } TapeDef;
static const TapeDef TAPES[N_TAPES] = {
    { "MANIAC - WORLD OF A PSYCHO 94", "WORLD OF A PSYCHO",
      "LEGEND: A SCREAM REPEATS ON THE LAST TRACK, ONE NOBODY RECORDED.",
      "TRUTH: A CHEAP 4-TRACK PUSHED INTO THE RED. NOTHING ELSE.", "THE HOLLOW" },
    { "LIL RAMSEY - GOIN UNDACOVA 94", "GOIN UNDACOVA",
      "LEGEND: RUN IT BACKWARDS AND IT SPEAKS A NAME THAT VANISHED.",
      "TRUTH: TAPE WOBBLE AND A STORY THAT GREW EVERY TIME IT WAS DUBBED.", "THE HOLLOW" },
    { "PSYCHO - THE RETURN OF PSYCHO 95", "THE RETURN OF PSYCHO",
      "LEGEND: THE HORROR SAMPLE LOOPS AND THE ROOM TURNS COLD.",
      "TRUTH: A BORROWED VHS AND A FOUR-TRACK BOUNCE AT 3 A.M.", "CRUMP AVENUE" },
    { "TEN WANTED MEN - WANTED D.O.A. 95", "WANTED DEAD OR ALIVE",
      "LEGEND: TEN VOICES ON ONE TAPE. ONE OF THEM WAS ALREADY DEAD.",
      "TRUTH: TEN RAPPERS, ONE MICROPHONE AND TOO MUCH REVERB.", "CRUMP AVENUE" },
    { "CHILDREN OF CORN - THE SINGLE 95", "THE SINGLE",
      "LEGEND: THE TAPE NEVER LEFT THE BLOCK. NOBODY WILL SAY WHO HAS IT.",
      "TRUTH: KIDS MAKING SCARY MUSIC BECAUSE THE STREETS WERE SCARIER.", "ORANGE MOUND" },
    { "H.O.H. - LIVIN IN A CASKET 95", "LIVIN IN A CASKET",
      "LEGEND: FOUND IN AN OPEN CASKET, STILL PLAYING TO AN EMPTY ROOM.",
      "TRUTH: A TINY PRESSING, A LOT OF IMAGINATION, AND A 2017 /X/ THREAD.", "ORANGE MOUND" },
    { "MR TINIMAINE - 19 TINI 5 95", "19 TINI 5",
      "LEGEND: IT PLAYS A SONG NOBODY CUT, IN A ROOM NOBODY IS IN.",
      "TRUTH: A TR-808, A CRACKED SAMPLER AND ONE LONG NIGHT.", "WOLF RIVER" },
    { "N.O.D. - NIGGAZ OF DESTRUCTION 96", "NIGGAZ OF DESTRUCTION",
      "LEGEND: THE HEAVIEST OF THE EIGHT. IT STOPS WHEN SOMEONE WILL DIE.",
      "TRUTH: LOW END PUSHED UNTIL THE CASSETTE SATURATED. THAT IS ALL.", "WOLF RIVER" },
};

typedef struct { const char *name, *kind, *effect, *desc, *where; } RelicDef;
static const RelicDef RELICS[N_RELICS] = {
    { "CASKET NAIL", "TALISMAN", "+50% GUN DAMAGE", "PRISED FROM THE LID OF A CHILD'S COFFIN.", "THE HOLLOW" },
    { "OBSIDIAN SIGNET", "RING", "+25 MAX HEALTH", "BLACK STONE SET IN A DEAD MAN'S GOLD.", "CRUMP AVENUE" },
    { "808 COWBELL CHARM", "TALISMAN", "FIRE 35% FASTER", "A COWBELL THAT RINGS WITHOUT A HAND.", "ORANGE MOUND" },
    { "WOLF RIVER TOOTH", "TALISMAN", "FAST HEALTH REGEN", "ONE TOOTH FROM SOMETHING IN THE RIVER.", "WOLF RIVER" },
    { "RED-LIGHT BAND", "RING", "+50% CASH FROM KILLS", "IT GLOWS UNDER THE CRYPT STUDIO'S RED LIGHT.", "CRUMP AVENUE" },
    { "GOLD GRILL CHAIN", "JEWELRY", "-35% DAMAGE TAKEN", "A PAWN-SHOP CHAIN THAT DRINKS BULLETS.", "WOLF RIVER" },
};

typedef struct { const char *name; int dmg, rate, range, ammo_max; } WeaponDef;
static const WeaponDef WPN[N_WEAP] = {
    { "PISTOL", 22, 16, 12, 120 },
    { "SHOTGUN", 58, 34, 9, 40 },
    { "SMG", 11, 5, 11, 180 },
};
static const char *const WSHORT[N_WEAP] = { "PST", "SHOT", "SMG" };

static const char *const GANGS[N_DIST] = { "CASKET CREW", "CRUMP HOUNDS", "MOUND SYNDICATE", "WOLF RIVER KINGS" };

typedef struct { float x, z, hx, hz, yaw, walk, speed; int hp, maxhp, cd, dead_t; u8 alive, leader; } Gang;
static Gang en[N_DIST][N_ENEMY];
static const float ESPAWN[N_DIST][N_ENEMY][2] = {
    { { 8, 2 }, { -12, 2 }, { -0.5f, 28 }, { 28, 4 } },
    { { -2, -24 }, { 4, 10 }, { 28, 8 }, { -6, 0 } },
    { { -10, 4 }, { 12, 4 }, { 28, 6 }, { -24, 10 } },
    { { -4, -6 }, { 8, 6 }, { 24, 10 }, { -6, 18 } },
};
static const float SAFE[N_DIST][2] = { { 0, 18 }, { 0, 36 }, { 0, 0 }, { 0, 0 } };
static Look glook[N_DIST];

enum { PK_TAPE, PK_RELIC, PK_WEAPON, PK_AMMO };
typedef struct { u8 kind, arg, taken; float x, z; } Pickup;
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

void street_init(void)
{
    if (inited) return;
    inited = 1;
    memset(PK, 0, sizeof PK);
    for (int i = 0; i < N_PICK; i++) {
        int d = PKDEF[i].district;
        Pickup *p = &PK[d].p[PK[d].n++];
        p->kind = PKDEF[i].kind; p->arg = PKDEF[i].arg; p->taken = 0; p->x = PKDEF[i].x; p->z = PKDEF[i].z;
    }
    for (int d = 0; d < N_DIST; d++) PK[d].district = (u8)d;
    /* four gang looks: original crews with their own colours, all built on the town body builder */
    npc_look(&glook[0], 0, 3, HAIR_SHORT, 0, 1, 2, 4, 4, 4, 1.00f, 1.02f);   // Casket Crew: black on black
    npc_look(&glook[1], 0, 5, HAIR_MULLET, 1, 0, 1, 0, 4, 5, 1.01f, 1.04f);  // Crump Hounds: red top
    npc_look(&glook[2], 0, 4, HAIR_SHORT, 2, 2, 0, 3, 2, 4, 0.99f, 1.00f);   // Mound Syndicate: green
    npc_look(&glook[3], 0, 6, HAIR_BALD, 0, 3, 3, 6, 4, 0, 1.02f, 1.06f);     // Wolf River Kings: gold
    shoot_cd = 0; regen_t = 0; regen_acc = 0;
}

void street_enter_district(int d)
{
    if (d < 0 || d >= N_DIST) d = 0;
    st_district = d;
    spawn_district(d);
    static const char *const ENTER[N_DIST] = {
        "THE HOLLOW: CASKET CREW TURF.",
        "CRUMP AVENUE: CRUMP HOUNDS TURF.",
        "ORANGE MOUND: MOUND SYNDICATE TURF.",
        "WOLF RIVER: WOLF RIVER KINGS TURF.",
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
    life_say("WASTED. THE BLOCK TAKES $50.");
    sfx(SFX_BAIL);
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
    st_kills++;
    if (!ms_complete && ms_step == 0 && d == ms_chapter && ms_gang_kills < 4) ms_gang_kills++;
    int reward = 25 + srnd(20) + (g->leader ? 60 : 0);
    if (st_equip == 4) reward = reward * 3 / 2;
    money += reward;
    if (st_heat < 5) st_heat++;
    st_heat_cd = 1500;
    if (g->leader) life_say("GANG LEADER DOWN. THE BLOCK NOTICED.");
    else life_say("GANG MEMBER DOWN.");
    sfx(SFX_HIT);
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
 * Four chapters, one for each gang. Each chapter: kill four members of the crew that holds the block,
 * recover the talisman/ring/jewelry they took from D-Ray, and take both tapes the crew kept. The whole
 * arc uses all four gangs, all six relic pickups and all eight sigil tapes. The legend is debunked in the
 * last message: the curse was a story used to sell bootleg dubs; the crews and the killing are original
 * fiction. State is session RAM, like the rest of the street layer. */
enum { MS_KILL, MS_RELIC, MS_TAPES, MS_DONE };
typedef struct {
    const char *turf, *gang, *kill_msg, *relic_msg, *done_msg;
    u8 district, relic_mask, tape_mask;
    int reward;
} ChapterDef;
static const ChapterDef CHAPTERS[N_DIST] = {
    { "HOLLOW", "CASKET CREW",
      "CASKET CREW BROKE. FIND THE NAIL.",
      "NAIL TAKEN. TAKE BOTH TAPES.",
      "HOLLOW CLEAR. CRUMP HOUNDS NEXT.",
      0, 0x01, 0x03, 200 },
    { "CRUMP", "CRUMP HOUNDS",
      "HOUNDS DOWN. FIND BOTH RELICS.",
      "RELICS TAKEN. TAKE BOTH TAPES.",
      "CRUMP CLEAR. ORANGE MOUND NEXT.",
      1, 0x12, 0x0c, 300 },
    { "MOUND", "MOUND SYNDICATE",
      "MOUND BROKE. FIND THE COWBELL.",
      "COWBELL TAKEN. TAKE BOTH TAPES.",
      "MOUND CLEAR. WOLF RIVER IS LAST.",
      2, 0x04, 0x30, 400 },
    { "RIVER", "WOLF RIVER KINGS",
      "KINGS DOWN. FIND BOTH RELICS.",
      "RELICS TAKEN. TAKE LAST TAPES.",
      "EIGHT TAPES. THE CURSE WAS A LIE.",
      3, 0x28, 0xc0, 1000 },
};
static int bit_count(int v) { int n = 0; while (v) { n += v & 1; v >>= 1; } return n; }

static void mission_tick(void)
{
    if (ms_complete) return;
    if (ms_msg_hold > 0) { ms_msg_hold--; return; }
    if (ms_chapter < 0 || ms_chapter >= N_DIST) ms_chapter = 0;
    for (;;) {
        const ChapterDef *c = &CHAPTERS[ms_chapter];
        if (ms_step == MS_KILL) {
            if (ms_gang_kills < 4) return;
            ms_step = MS_RELIC;
            if ((st_relic_mask & c->relic_mask) != c->relic_mask) { life_say(c->kill_msg); ms_msg_hold = 120; return; }
        }
        if (ms_step == MS_RELIC) {
            if ((st_relic_mask & c->relic_mask) != c->relic_mask) return;
            ms_step = MS_TAPES;
            if ((st_tape_mask & c->tape_mask) != c->tape_mask) { life_say(c->relic_msg); ms_msg_hold = 120; return; }
        }
        if (ms_step == MS_TAPES) {
            if ((st_tape_mask & c->tape_mask) != c->tape_mask) return;
            ms_step = MS_DONE;
            money += c->reward;
            if (ms_chapter == N_DIST - 1) {
                ms_complete = 1; life_say(c->done_msg); sfx(SFX_CROWD); ms_msg_hold = 300; return;
            }
            ms_chapter++; ms_step = MS_KILL; ms_gang_kills = 0;
            life_say(c->done_msg); sfx(SFX_CROWD); ms_msg_hold = 180; return;
        }
        return;
    }
}

void street_objective_draw(u16 *fb)
{
    char b[64];
    int c = ms_chapter; if (c < 0 || c >= N_DIST) c = 0;
    const ChapterDef *cd = &CHAPTERS[c];
    if (ms_complete) snprintf(b, sizeof b, "STORY COMPLETE: THE BLOCK IS YOURS");
    else if (ms_step == MS_KILL) snprintf(b, sizeof b, "CH%d KILL %s %d/4", c + 1, cd->gang, ms_gang_kills > 4 ? 4 : ms_gang_kills);
    else if (ms_step == MS_RELIC) {
        if (bit_count(cd->relic_mask) > 1) snprintf(b, sizeof b, "CH%d FIND BOTH %s RELICS %d/2", c + 1, cd->turf, bit_count(st_relic_mask & cd->relic_mask));
        else {
            int ri = 0; while (ri < N_RELICS && !(cd->relic_mask & (1 << ri))) ri++;
            snprintf(b, sizeof b, "CH%d FIND THE %s", c + 1, ri < N_RELICS ? RELICS[ri].name : "RELIC");
        }
    } else snprintf(b, sizeof b, "CH%d TAKE %s TAPES %d/2", c + 1, cd->turf, bit_count(st_tape_mask & cd->tape_mask));
    if (ms_complete) draw_text_fit(fb, font_ui_bin, 128, 171, b, RGB15(16, 30, 18), 246);
    else if (ms_step == MS_RELIC) draw_text_fit(fb, font_ui_bin, 128, 171, b, RGB15(24, 30, 12), 246);
    else draw_text_fit(fb, font_ui_bin, 128, 171, b, RGB15(31, 26, 8), 246);
}

static void pickups(float px, float pz, int d, int on_foot)
{
    if (d < 0 || d >= N_DIST) return;
    PickupList *L = &PK[d];
    for (int i = 0; i < L->n; i++) {
        Pickup *p = &L->p[i];
        if (p->taken) continue;
        float dx = p->x - px, dz = p->z - pz;
        if (dx * dx + dz * dz > 1.7f * 1.7f) continue;
        if (!on_foot && p->kind != PK_TAPE) continue;
        p->taken = 1;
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
            life_say(w == 1 ? "SHOTGUN FOUND. PRESS X TO SWITCH." : "SMG FOUND. PRESS X TO SWITCH.");
        } else {
            st_ammo[0] += 12; if (st_ammo[0] > WPN[0].ammo_max) st_ammo[0] = WPN[0].ammo_max;
            if (st_have_mask & 2) { st_ammo[1] += 8; if (st_ammo[1] > WPN[1].ammo_max) st_ammo[1] = WPN[1].ammo_max; }
            if (st_have_mask & 4) { st_ammo[2] += 30; if (st_ammo[2] > WPN[2].ammo_max) st_ammo[2] = WPN[2].ammo_max; }
            sfx(SFX_COIN); life_say("AMMO PICKED UP.");
        }
    }
}

static void satchel_input(u32 kd)
{
    if (kd & (KEY_L | KEY_B | KEY_START)) { st_satchel = 0; sfx(SFX_UI); return; }
    if (kd & KEY_LEFT) { st_tab = (st_tab + 2) % 3; st_sel = 0; sfx(SFX_UI); }
    if (kd & KEY_RIGHT) { st_tab = (st_tab + 1) % 3; st_sel = 0; sfx(SFX_UI); }
    int n = st_tab == 0 ? N_TAPES : st_tab == 1 ? N_RELICS : 0;
    if (!n) return;
    if (st_sel >= n) st_sel = n - 1;
    if (kd & KEY_UP) { st_sel = (st_sel + n - 1) % n; sfx(SFX_UI); }
    if (kd & KEY_DOWN) { st_sel = (st_sel + 1) % n; sfx(SFX_UI); }
    if (st_tab == 1 && (kd & KEY_A)) {
        int old = st_equip;
        if (!(st_relic_mask & (1 << st_sel))) { life_say("YOU DO NOT HAVE THAT RELIC YET."); sfx(SFX_BELL); return; }
        st_equip = (st_equip == st_sel) ? -1 : st_sel;
        apply_equip(old);
        sfx(SFX_OK);
    }
}

void street_update(u32 kd, u32 kh, float *px, float *pz, float *pyaw, int d, int can_act, int in_car,
                   int (*blocked)(float, float))
{
    (void)kh;
    if (d < 0 || d >= N_DIST) d = 0;
    st_district = d; st_px = *px; st_pz = *pz;
    if (st_satchel) { satchel_input(kd); return; }
    if (!ms_started) { ms_started = 1; life_say("UNKNOWN: D-RAY DEAD. GET THE TAPES."); }
    if (can_act && !in_car) {
        if (kd & KEY_L) { st_satchel = 1; st_tab = 0; st_sel = 0; sfx(SFX_UI); return; }
        if (kd & KEY_X) {
            for (int k = 1; k <= N_WEAP; k++) {
                int w = (st_weapon + k) % N_WEAP;
                if (st_have_mask & (1 << w)) { st_weapon = w; sfx(SFX_UI); break; }
            }
        }
        if ((kd & KEY_Y) && shoot_cd <= 0) street_fire(*px, *pz, *pyaw, d);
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
            if (g->dead_t > 90) continue;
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
        box(-0.10f, -0.10f, -0.10f, 0.10f, 0.10f, 0.10f, 252, 226, 120);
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
    for (int i = 0; i < 5; i++) fill_rect(fb, 206 + i * 7, 13, 210 + i * 7, 17, i < st_heat ? RGB15(31, 8, 8) : RGB15(12, 12, 16));
    if (st_equip >= 0) fill_rect(fb, 243, 12, 248, 17, RGB15(31, 26, 8));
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
        y += 11;
    }
    fill_rect(fb, 6, 132, 250, 175, RGB15(1, 1, 3));
    fill_rect(fb, 6, 132, 250, 133, RGB15(29, 23, 7));
    int ty = 135;
    int got = (st_tape_mask & (1 << st_sel)) != 0;
    if (got) {
        st_wrap(fb, 10, &ty, 236, TAPES[st_sel].legend, RGB15(31, 28, 12), 10, 170);
        st_wrap(fb, 10, &ty, 236, TAPES[st_sel].truth, RGB15(24, 25, 31), 10, 170);
    } else {
        char b[80];
        snprintf(b, sizeof b, "NOT FOUND. SEARCH %s.", TAPES[st_sel].where);
        st_wrap(fb, 10, &ty, 236, b, RGB15(31, 14, 20), 10, 170);
        st_wrap(fb, 10, &ty, 236, "TAPES ARE THE PINK BLIPS ON THE PHONE MAP.", RGB15(22, 23, 28), 10, 170);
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
    st_wrap(fb, 10, &y, 236,
            "JULY 2017. AN ANON ON 4CHAN /X/ SAID EIGHT 1990S MEMPHIS TAPES WERE CURSED: MURDER "
            "VICTIMS' SOULS TRAPPED IN THE TAPE. LISTENING CAUSES DREAD AND HALLUCINATIONS.",
            RGB15(31, 28, 12), 10, 172);
    y += 2;
    st_wrap(fb, 10, &y, 236,
            "TRUTH: CHEAP 4-TRACKS, WORN CASSETTES AND A TR-808. HORRORCORE IMAGERY WAS REBELLION "
            "AND A METAPHOR FOR POVERTY AND VIOLENCE. THE CURSE IS A STORY.",
            RGB15(24, 25, 31), 10, 172);
    y += 2;
    st_wrap(fb, 10, &y, 236,
            "TURF: HOLLOW-CASKET. CRUMP-HOUNDS. MOUND SYNDICATE. RIVER-KINGS.",
            RGB15(31, 14, 20), 10, 172);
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
        else snprintf(tb, sizeof tb, "%s", TABS[i]);
        if (i == st_tab) fill_rect(fb, x - 4, 29, x + 72, 41, RGB15(24, 12, 4));
        draw_text(fb, font_ui_bin, x, 31, tb, i == st_tab ? RGB15(31, 31, 31) : RGB15(20, 21, 27));
    }
    fill_rect(fb, 0, 176, 256, 192, RGB15(3, 3, 7)); fill_rect(fb, 0, 176, 256, 177, RGB15(29, 23, 7));
    if (st_tab == 0) satchel_tapes(fb);
    else if (st_tab == 1) satchel_relics(fb);
    else satchel_lore(fb);
    draw_text_fit(fb, font_ui_bin, 128, 180, "L/B:CLOSE L/R:TAB UP/DOWN:PICK A:EQUIP", RGB15(20, 21, 27), 240);
}
