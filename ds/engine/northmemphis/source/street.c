// Memphis Sigil: North Memphis - the sigil ritual street layer (MS-20 / MS-21 / MS-31).
// The lore is real. Kill a producer, hold R on the body to record the murder audio, press the tape at the
// TAPE LAB, sell the cursed dub on the corner, and FEAR feeds the sigil. Eight tapes summon the devil and
// make you the biggest rapper in Memphis. The eight producers guard the eight masters.
#include "icw.h"
#include "street.h"
#include "econ.h"
#include "masters.h"
#include "death_sfx.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "font_ui_bin.h"
#include "font_big_bin.h"

#define N_WEAP 3
#define N_DIST 7
#define N_ENEMY 4
#define N_BLOOD 14
#define REC_FRESH 1200          /* frames a body is fresh: 20 s at 60 fps (the world loop runs once per vblank) */
#define REC_FRESH_MIC 1800      /* with the studio MIC: 30 s */
#define REC_FRAMES 72           /* hold R for 1.2 s */
#define FEAR_IDLE 3600          /* 60 s with no cursed sale and no fresh body: FEAR falls one step */
#define HEAT_IDLE 3600          /* 60 s: one HEAT star off */

/* ---- state (globals so the emulator probe can read them by ELF symbol) */
int st_hp = 100, st_maxhp = 100;
int st_ammo[N_WEAP] = { 24, 0, 0 };
int st_clip[N_WEAP] = { 12, 0, 0 };     // rounds loaded in the magazine
int st_have_mask = 1;          // bit 0 pistol (always), bit 1 shotgun, bit 2 SMG
int st_weapon = 0;
int st_story_step = 0, st_story_master = -1;   // 0 kill, 1 record, 2 press, 3 sell, 4 all eight tapes
int first_job_done = 0, club_shows = 0, payout_t = 0, payout_cash = 0, job_retry_t = 0;
static int st_hit_t = 0;                  // hit marker frames after a round lands
int st_kills = 0, st_shots = 0, st_hits = 0, st_busted = 0;
int st_district = 0;
/* ---- pimping quest: hooker trust (fs order), crew count, gifts and safe streak (saved in bytes 2-3) ---- */
const unsigned char pimp_hooker_fs[PIMP_GIRLS] = { 24, 28, 32, 36, 40, 41 };
unsigned char hooker_trust[PIMP_GIRLS];
int pimp_jewel, pimp_suit, pimp_safe;
int pimp_crew_count(void)
{
    int n = 0;
    for (int i = 0; i < PIMP_GIRLS; i++) if (hooker_trust[i] >= 2) n++;
    return n;
}
float st_px = 0, st_pz = 0, st_pyaw = 180;
int st_rec_prog = 0, st_rec_need = REC_FRAMES, st_near_body = -1, st_rec_on = 0;
int st_near_buyer = -1;
int st_style = 0;               /* player look 0..2 (world.c player_look) */
float st_buy_x[N_DIST][2] = { { -5.5f, 5.5f }, { -8.0f, 8.0f }, { -8.0f, 4.0f }, { -8.0f, 4.0f }, { -5.5f, 5.5f }, { -5.5f, 5.5f }, { -5.5f, 5.5f } };
float st_buy_z[N_DIST][2] = { { 5.5f, -5.5f }, { 8.0f, 8.0f }, { 4.0f, 4.0f }, { 4.0f, 4.0f }, { 5.5f, -5.5f }, { 5.5f, -5.5f }, { 5.5f, -5.5f } };

static int card_kind = 0, card_t = 0;   /* WASTED / BUSTED banner: 1 wasted, 2 busted */
static float blood_x[N_BLOOD], blood_z[N_BLOOD];
static int blood_n;
static int st_has_save = 0;
static int st_heat_cd = HEAT_IDLE, st_fear_cd[N_DIST];
static int shoot_cd;
int st_fx_t = 0, st_muzzle = 0;
static float st_fx_x, st_fx_z, st_muz_x, st_muz_z;
static int reload_cd = 0, reload_w = 0;
static int st_wall_t = 0; static float st_wall_x = 0, st_wall_z = 0;
static int story_t = 0; static char story_head[32], story_line[64];
static int last_sample_val = 0, story_fear_seen = 0, story_press_seen = 0;
static int (*st_blocked)(float, float);

/* GTA table values (ds/presets/gta_tables.json) drive the guns: Colt45 pistol 25 dmg / 12 rounds,
 * shotgun 100 dmg close / wide pellets, Uzi SMG 20 dmg / 25 rounds. Tuned for DS frame counts:
 * 60 fps, 15 frames = 250 ms. dmg = damage per pellet, reload = frames, spread = degrees. */
typedef struct { const char *name, *shortn; int dmg, rate, range, ammo_max, clip, reload, pellets, fullauto; float spread; } WeaponDef;
static const WeaponDef WPN[N_WEAP] = {
    { "PISTOL",  "PST",  25, 15, 26, 120, 12, 21, 1, 0,  0.0f },
    { "SHOTGUN", "SHOT", 15, 30, 15,  40,  6, 45, 7, 0, 11.0f },
    { "SMG",     "SMG",  11,  5, 24, 180, 25, 30, 1, 1,  2.5f },
};
static const char *const WSHORT[N_WEAP] = { "PST", "SHOT", "SMG" };
static const char *const DIST_NAME[N_DIST] = { "SMOKEY CITY", "FRAYSER", "RALEIGH", "HYDE PARK", "WHITEHAVEN", "RIVERSIDE", "THE PYRAMID" };
static const float SAFE[N_DIST][2] = { { 0, 18 }, { 0, 6 }, { 0, 6 }, { 0, 4 }, { 0, 18 }, { 0, 18 }, { 0, 18 } };

/* enemies: [leader A, guard A, leader B, guard B] in each district. Struct offsets are read by the probe (stride 48):
 * 0 x, 4 z, 8 hx, 12 hz, 16 yaw, 20 walk, 24 speed, 28 hp, 32 maxhp, 36 cd, 40 dead_t, 44 alive, 45 leader. */
typedef struct { float x, z, hx, hz, yaw, walk, speed; int hp, maxhp, cd, dead_t; u8 alive, leader; } Gang;
Gang en[N_DIST][N_ENEMY];
/* physics and the one-record rule live in side arrays so the probe's Gang stride stays 48 bytes */
static float gang_vx[N_DIST][N_ENEMY], gang_vz[N_DIST][N_ENEMY];
static u8 gang_recorded[N_DIST][N_ENEMY];
u8 gang_state[N_DIST][N_ENEMY];    /* ST_GUARD..ST_COWER */
u8 gang_die[N_DIST][N_ENEMY];      /* death sound id = the crew's master 0..7 (DSFX order) */
u8 gang_wep[N_DIST][N_ENEMY];      /* crew weapon id, CW_* */
u8 gang_alert[N_DIST][N_ENEMY];    /* gunfire alert frames (they chase beyond 15 m) / flee timer */
u8 gang_shot[N_DIST][N_ENEMY];     /* muzzle flash frames */
int st_crew_shots = 0, last_death_id = -1;   /* probe reads these */
int st_gun_t = 0; float st_gun_x = 0, st_gun_z = 0;
static Look glook[N_DIST], blook[N_DIST];

/* MS-28 crew weapons: the master's crew carries his gun. dmg = hit damage, rate = frames between shots,
 * acc = % hit chance near the muzzle, fall = % lost per metre. Leaders add +2 damage and +8 acc. */
enum { CW_FIST, CW_PISTOL, CW_SMG, CW_SHOTGUN, CW_N };
typedef struct { const char *name; int dmg, rate, acc, fall; } CrewWpn;
static const CrewWpn CWPN[CW_N] = {
    { "FIST", 0, 0, 0, 0 },
    { "PISTOL", 5, 66, 42, 3 },
    { "SMG", 3, 22, 32, 3 },
    { "SHOTGUN", 9, 100, 60, 5 },
};
static const float CWR[CW_N] = { 1.8f, 10.0f, 8.5f, 5.5f };
static const u8 MWEP[8] = { CW_PISTOL, CW_SMG, CW_SHOTGUN, CW_PISTOL, CW_SMG, CW_SHOTGUN, CW_PISTOL, CW_SHOTGUN };

static int inited;
static u32 srng = 0x901901u;
static int srnd(int n) { srng = srng * 1664525u + 1013904223u; return (int)((srng >> 16) % (u32)n); }
/* Which two masters belong to each district: Smokey 0/1, Frayser 2, Raleigh 4/5, Hyde 7, Whitehaven 3,
 * Riverside none (final warehouse), Pyramid 6. Every master is still reachable and recorded the same way. */
static const signed char DIST_MASTERS[N_DIST][2] = { { 0, 1 }, { 2, -1 }, { 4, 5 }, { 7, -1 }, { 3, -1 }, { -1, -1 }, { 6, -1 } };
static int master_for_row(int d, int i)
{
    if (d < 0 || d >= N_DIST) return 0;
    int m = DIST_MASTERS[d][i >= 2 ? 1 : 0];
    if (m < 0) m = DIST_MASTERS[d][0];
    return m < 0 ? 7 : m;                              /* Riverside guards use the N.O.D. kit for sound */
}
static int master_of(int d, int i)
{
    if (d < 0 || d >= N_DIST || (i != 0 && i != 2)) return -1;
    return DIST_MASTERS[d][i / 2];
}
static int body_fresh(int d, int i)
{
    const Gang *g = &en[d][i];
    return !g->alive && !gang_recorded[d][i] && g->dead_t < (econ_has(EC_GEAR_MIC) ? REC_FRESH_MIC : REC_FRESH);
}
static void story_set(const char *head, const char *line, int t)
{
    snprintf(story_head, sizeof story_head, "%s", head);
    snprintf(story_line, sizeof story_line, "%s", line);
    story_t = t;
}

static void spawn_district(int d)
{
    for (int i = 0; i < N_ENEMY; i++) {
        Gang *g = &en[d][i];
        int m = master_of(d, i);
        g->leader = (u8)(m >= 0);
        if (m >= 0) { g->hx = MASTERS[m].x + ((i == 0 || i == 2) ? 0.0f : ((i & 1) ? 1.8f : -1.8f)); g->hz = MASTERS[m].z + ((i == 0 || i == 2) ? 0.0f : 1.6f); }
        else if (DIST_MASTERS[d][0] < 0) {              /* Riverside: dock guards around the crossroads */
            g->hx = ((i & 1) ? 6.0f : -6.0f); g->hz = (i >= 2 ? 6.0f : -6.0f);
        } else {                                        /* guards: one per leader slot, or extra guards for a one-master district */
            int fm = master_for_row(d, i);
            float ox = (i == 1) ? 1.8f : (i == 2) ? -1.8f : 2.8f;
            float oz = (i == 1) ? 1.6f : (i == 2) ? 2.0f : -1.6f;
            g->hx = MASTERS[fm].x + ox; g->hz = MASTERS[fm].z + oz;
        }
        g->x = g->hx; g->z = g->hz; g->yaw = 180; g->walk = 0; g->speed = 0;
        g->maxhp = g->leader ? 110 : 55; g->hp = g->maxhp;
        g->cd = 30 + i * 17; g->dead_t = 0; g->alive = 1;
        gang_vx[d][i] = gang_vz[d][i] = 0; gang_recorded[d][i] = 0;
        int cm = master_for_row(d, i);
        gang_state[d][i] = ST_GUARD; gang_alert[d][i] = 0; gang_shot[d][i] = 0;
        gang_die[d][i] = (u8)cm; gang_wep[d][i] = MWEP[cm];
    }
}

void street_init(void)
{
    if (inited) return;
    inited = 1;
    npc_look(&glook[0], 0, 5, HAIR_SHORT, 0, 1, 0, 3, 3, 4, 1.00f, 1.02f);    /* black on black */
    npc_look(&glook[1], 0, 6, HAIR_MULLET, 0, 1, 1, 0, 4, 5, 1.01f, 1.04f);   /* red top */
    npc_look(&glook[2], 0, 8, HAIR_SHORT, 0, 1, 0, 3, 2, 4, 0.99f, 1.00f);    /* green */
    npc_look(&glook[3], 0, 7, HAIR_BALD, 0, 1, 3, 6, 4, 0, 1.02f, 1.06f);     /* gold */
    npc_look(&blook[0], 0, 6, HAIR_SHORT, 0, 1, 1, 4, 3, 4, 1.00f, 1.04f);
    npc_look(&blook[1], 0, 7, HAIR_CURLY, 0, 1, 2, 2, 5, 4, 0.98f, 1.0f);
    npc_look(&blook[2], 0, 5, HAIR_BALD, 0, 1, 3, 5, 2, 4, 1.02f, 1.05f);
    npc_look(&blook[3], 0, 8, HAIR_LONG, 0, 1, 0, 1, 4, 5, 0.99f, 1.02f);
    shoot_cd = 0;
    for (int d = 0; d < N_DIST; d++) st_fear_cd[d] = FEAR_IDLE;
}

static int st_s8(float v) { int q = (int)(v * 2.0f + (v < 0 ? -0.5f : 0.5f)); return q < -128 ? -128 : q > 127 ? 127 : q; }

/* ---- save block (44 bytes, see street.h and caw.c): 0-3 unused, 4-7 player spot s16 (quarter metres),
 * 8 HP, 9-11 ammo, 12 guns, 13 gun, 14 masters, 15 gear, 16-18 FEAR[0..6] packed 3 bits each,
 * 19 ending (bits 0-1) plus first-job bit 4 and show-night bits 5-7,
 * 20 HEAT, 21 district, 22 plain dubs, 23 cursed dubs, 24-31 two saved producers (hp|alive, dead_t/8, x, z s8),
 * 2-3 pimping quest (2 bits trust per girl, jewel, suit, safe streak), 32 sample value, 33 sample kind,
 * 40 = 3 (7-district recipe block; old saves use 2 and keep FEAR[0..3] in bytes 16-19), 41-43 car. */
void street_save_state(u8 out[STREET_SAVE_BYTES])
{
    memset(out, 0, STREET_SAVE_BYTES);
    int xx = (int)(st_px * 4.0f + (st_px < 0 ? -0.5f : 0.5f)), zz = (int)(st_pz * 4.0f + (st_pz < 0 ? -0.5f : 0.5f));
    if (xx < -32768) xx = -32768; else if (xx > 32767) xx = 32767;
    if (zz < -32768) zz = -32768; else if (zz > 32767) zz = 32767;
    out[4] = (u8)xx; out[5] = (u8)((u16)xx >> 8); out[6] = (u8)zz; out[7] = (u8)((u16)zz >> 8);
    int hp = st_hp; if (hp < 1) hp = 1; else if (hp > 255) hp = 255;
    out[8] = (u8)hp;
    for (int w = 0; w < N_WEAP; w++) {                      /* 9-11: total rounds (magazine + reserve) */
        int n = st_ammo[w] + st_clip[w];
        if (!(st_have_mask & (1 << w))) n = 0;
        if (n < 0) n = 0; else if (n > 255) n = 255;
        out[9 + w] = (u8)n;
    }
    out[12] = (u8)st_have_mask; out[13] = (u8)st_weapon;
    out[14] = (u8)ec_masters; out[15] = (u8)ec_upgrades;
    { int fb = 0; for (int d = 0; d < N_DIST; d++) { int f = ec_fear[d]; if (f < 0) f = 0; if (f > 5) f = 5; fb |= f << (d * 3); }
      out[16] = (u8)(fb & 255); out[17] = (u8)((fb >> 8) & 255); out[18] = (u8)((fb >> 16) & 255);
      out[19] = (u8)((world_ending & 3) | ((((club_shows & 7) << 1) | (first_job_done ? 1 : 0)) << 4)); }
    out[20] = (u8)ec_heat; out[21] = (u8)st_district;
    out[22] = (u8)ec_plain; out[23] = (u8)ec_cursed;
    int gd = st_district; if (gd < 0 || gd >= N_DIST) gd = 0;
    if (inited) {
        for (int k = 0; k < 2; k++) {
            const Gang *g = &en[gd][k * 2];
            int ghp = g->hp; if (ghp < 0) ghp = 0; else if (ghp > 127) ghp = 127;
            out[STREET_GANG_OFF + k * 4 + 0] = (u8)(ghp | (g->alive ? 0x80 : 0));
            int dt = g->dead_t; if (dt < 0) dt = 0; else if (dt > 1200) dt = 1200;
            out[STREET_GANG_OFF + k * 4 + 1] = (u8)(dt / 8);
            out[STREET_GANG_OFF + k * 4 + 2] = (u8)(s8)st_s8(g->x);
            out[STREET_GANG_OFF + k * 4 + 3] = (u8)(s8)st_s8(g->z);
        }
    }
    out[0] = (u8)(ec_recorded & 255); out[1] = (u8)((ec_recorded >> 8) & 255);   /* recorded sound kinds (MS-28) */
    {   /* pimping quest: 6 x 2 bits trust, jewel, suit, 2 bits safe streak */
        u16 pb = 0;
        for (int i = 0; i < PIMP_GIRLS; i++) pb |= (u16)(hooker_trust[i] & 3) << (i * 2);
        if (pimp_jewel) pb |= 1u << 12;
        if (pimp_suit) pb |= 1u << 13;
        pb |= (u16)(pimp_safe & 3) << 14;
        out[2] = (u8)(pb & 255); out[3] = (u8)(pb >> 8);
    }
    out[32] = (u8)ec_sample_val; out[33] = (u8)ec_sample_kind;
    /* 34..39: the sample values of up to 12 cursed dubs, two per byte in nibbles (0 = the default 2) */
    {
        int n = ec_cursed; if (n > 12) n = 12;
        int base = ec_cursed - n;
        for (int i = 0; i < n; i++) {
            int v = ec_cstack[base + i]; if (v < 1) v = 1; if (v > 9) v = 9;
            if ((i & 1) == 0) out[34 + i / 2] = (u8)v;
            else out[34 + i / 2] = (u8)(out[34 + i / 2] | (v << 4));
        }
    }
    out[STREET_EXT_AT] = 3;
}

int street_state_present(const u8 in[STREET_SAVE_BYTES]) { return in[8] != 0; }

static int ld_ok = 0, ld_dist = 0;
static u8 ld_hp[2], ld_alive[2], ld_x[2], ld_z[2];
static u16 ld_dead[2];

void street_load_state(const u8 in[STREET_SAVE_BYTES])
{
    s16 xx = (s16)((u16)in[4] | ((u16)in[5] << 8)), zz = (s16)((u16)in[6] | ((u16)in[7] << 8));
    st_have_mask = in[12] | 1;
    for (int w = 0; w < N_WEAP; w++) {
        int total = in[9 + w];
        if (!(st_have_mask & (1 << w))) total = 0;
        if (total > WPN[w].clip + WPN[w].ammo_max) total = WPN[w].clip + WPN[w].ammo_max;
        st_clip[w] = total > WPN[w].clip ? WPN[w].clip : total;
        st_ammo[w] = total - st_clip[w];
    }
    st_weapon = in[13]; if (st_weapon >= N_WEAP || !(st_have_mask & (1 << st_weapon))) st_weapon = 0;
    st_maxhp = 100; st_hp = in[8]; if (st_hp < 1) st_hp = 1; else if (st_hp > st_maxhp) st_hp = st_maxhp;
    st_district = in[21]; if (st_district >= N_DIST) st_district = 0;
    st_px = xx / 4.0f; st_pz = zz / 4.0f; st_pyaw = 180;
    st_rec_prog = 0; st_rec_on = 0; st_near_body = -1; st_near_buyer = -1; shoot_cd = 0;
    reload_cd = 0; reload_w = 0; story_t = 0; st_wall_t = 0; story_fear_seen = 0; story_press_seen = 0;
    st_kills = 0; st_busted = 0; st_shots = 0; st_hits = 0;
    st_heat_cd = HEAT_IDLE;
    for (int d = 0; d < N_DIST; d++) st_fear_cd[d] = FEAR_IDLE;
    st_has_save = 1; ld_ok = 0; blood_n = 0;
    {   /* pimping quest block */
        u16 pb = (u16)(in[2] | (in[3] << 8));
        for (int i = 0; i < PIMP_GIRLS; i++) { unsigned t = (pb >> (i * 2)) & 3; hooker_trust[i] = (u8)(t > 2 ? 2 : t); }
        pimp_jewel = (pb >> 12) & 1; pimp_suit = (pb >> 13) & 1; pimp_safe = (pb >> 14) & 3;
    }
    if (in[STREET_EXT_AT] >= 2) {                    /* the recipe block: masters, gear, FEAR, stock, sample */
        econ_new_game();
        ec_masters = in[14]; ec_upgrades = in[15];
        if (in[STREET_EXT_AT] == 3) {                /* 7 districts: FEAR[0..6] packed 3 bits in 16-18, ending in 19 */
            int fb = in[16] | ((int)in[17] << 8) | ((int)in[18] << 16);
            for (int d = 0; d < N_DIST; d++) econ_set_fear(d, (fb >> (d * 3)) & 7);
            world_ending = in[19] & 3; if (world_ending > 2) world_ending = 0;
            first_job_done = ((in[19] >> 4) & 1) != 0;
            club_shows = (in[19] >> 5) & 7;
        } else {                                     /* old 4-district save: bytes 16-19 are FEAR[0..3] directly */
            for (int d = 0; d < N_DIST; d++) econ_set_fear(d, d < 4 ? in[16 + d] : 0);
            world_ending = 0;
        }
        final_night = 0;
        if (in[STREET_EXT_AT] < 3) { first_job_done = 0; club_shows = 0; }
        payout_t = job_retry_t = 0;
        econ_set_ending(world_ending);
        ec_heat = in[20]; if (ec_heat > 5) ec_heat = 5;
        if (world_ending == 1) ec_heat = 0; else if (world_ending == 2 && ec_heat < 5) ec_heat = 5;
        econ_set_stock(in[22], in[23] > EC_MAX_DUBS ? EC_MAX_DUBS : in[23]);
        {   /* put the pressed values of the top 12 cursed dubs back (0 = the default 2) */
            int total = ec_cursed, n = total > 12 ? 12 : total, base = total - n;
            for (int i = 0; i < n; i++) {
                int byte = in[34 + i / 2];
                int v = (i & 1) ? (byte >> 4) : (byte & 15);
                if (v >= 1 && v <= 9) ec_cstack[base + i] = v;
            }
        }
        ec_sample_val = in[32]; ec_sample_kind = in[33];
        if (ec_sample_kind >= EC_SAMPLE_N) ec_sample_kind = EC_SAMPLE_NONE;
        if (ec_sample_val == 0) ec_sample_kind = EC_SAMPLE_NONE;
        last_sample_val = ec_sample_val;
        ec_recorded = in[0] | ((int)in[1] << 8);
        if (ec_sample_kind > 0 && ec_sample_kind < EC_SAMPLE_N) ec_recorded |= 1 << ec_sample_kind;
        ld_dist = st_district;
        for (int k = 0; k < 2; k++) {
            u8 b0 = in[STREET_GANG_OFF + k * 4 + 0];
            ld_hp[k] = (u8)(b0 & 0x7f); ld_alive[k] = (u8)((b0 & 0x80) ? 1 : 0);
            ld_dead[k] = (u16)in[STREET_GANG_OFF + k * 4 + 1] * 8;
            ld_x[k] = (u8)(s8)in[STREET_GANG_OFF + k * 4 + 2];
            ld_z[k] = (u8)(s8)in[STREET_GANG_OFF + k * 4 + 3];
        }
        ld_ok = 1;
    } else {                                          /* an old save: keep the spot and the gun, start the recipe fresh */
        econ_new_game();
    }
}

void street_new_game(void)
{
    st_hp = 100; st_maxhp = 100; st_ammo[0] = 24; st_ammo[1] = st_ammo[2] = 0;
    st_clip[0] = 12; st_clip[1] = st_clip[2] = 0;
    st_have_mask = 1; st_weapon = 0;
    st_kills = 0; st_shots = 0; st_hits = 0; st_busted = 0;
    st_story_step = 0; st_story_master = -1;
    st_district = 0; st_px = 0; st_pz = 0; st_pyaw = 180;
    st_rec_prog = 0; st_rec_on = 0; st_near_body = -1; st_near_buyer = -1;
    st_has_save = 0; ld_ok = 0; shoot_cd = 0; blood_n = 0;
    st_gun_t = 0; st_crew_shots = 0; last_death_id = -1;
    reload_cd = 0; reload_w = 0; story_t = 0; st_wall_t = 0; last_sample_val = 0; story_fear_seen = 0; story_press_seen = 0;
    memset(hooker_trust, 0, sizeof hooker_trust); pimp_jewel = pimp_suit = pimp_safe = 0;
    world_ending = 0; final_night = 0;
    first_job_done = 0; club_shows = 0; payout_t = payout_cash = job_retry_t = 0; st_hit_t = 0;
    story_set("THE SIGIL RECIPE", "KILL. RECORD THE MURDER. PRESS. SELL. SUMMON THE DEVIL.", 240);
    st_heat_cd = HEAT_IDLE;
    for (int d = 0; d < N_DIST; d++) st_fear_cd[d] = FEAR_IDLE;
    econ_new_game();
    if (inited) for (int d = 0; d < N_DIST; d++) spawn_district(d);
}

int street_resume_district(void) { return st_has_save ? st_district : -1; }

int street_resume_place(float *px, float *pz, float *pyaw)
{
    if (!st_has_save) return 0;
    *px = st_px; *pz = st_pz; *pyaw = st_pyaw;
    return 1;
}

void street_place(float x, float z) { st_px = x; st_pz = z; }

void street_restore_gang(void)
{
    if (!ld_ok) return;
    ld_ok = 0;
    if (ld_dist != st_district || st_district < 0 || st_district >= N_DIST) return;
    for (int k = 0; k < 2; k++) {
        Gang *g = &en[st_district][k * 2];
        g->alive = ld_alive[k]; g->hp = ld_hp[k];
        if (g->alive) { if (g->hp < 1) g->hp = 1; if (g->hp > g->maxhp) g->hp = g->maxhp; } else g->hp = 0;
        g->dead_t = ld_dead[k];
        g->x = (s8)ld_x[k] / 2.0f; g->z = (s8)ld_z[k] / 2.0f; g->speed = 0;
    }
}

/* read-only summary for the save screen: district (chapter), masters complete, masters held (0..8), district */
void street_block_info(const u8 in[STREET_SAVE_BYTES], int *chapter, int *done, int *tapes, int *district)
{
    int d = 0, dn = 0, tp = 0;
    if (in[8] != 0) {
        int m = in[STREET_EXT_AT] >= 2 ? in[14] : 0;
        for (int i = 0; i < 8; i++) if (m & (1 << i)) tp++;
        dn = (m == 0xff);
        d = in[STREET_EXT_AT] >= 2 ? in[21] : in[22]; if (d >= N_DIST) d = 0;
    }
    if (chapter) *chapter = d;
    if (done) *done = dn;
    if (tapes) *tapes = tp;
    if (district) *district = d;
}

int street_mission_active(void) { return ec_heat >= 1 || st_kills > 0; }

int street_ambush(float px, float pz, int d)
{
    if (d < 0 || d >= N_DIST) return 0;
    static const float OX[3] = { 2.5f, -2.5f, 2.2f }, OZ[3] = { -8.0f, 8.0f, 9.0f };
    int n = 0;
    for (int i = 1; i < N_ENEMY && n < 3; i += 2) {            /* the guards roll up */
        Gang *g = &en[d][i];
        if (!g->alive) continue;
        float x = px + OX[n], z = pz + OZ[n];
        if (x < -34) x = -34; else if (x > 34) x = 34;
        if (z < -34) z = -34; else if (z > 34) z = 34;
        g->x = x; g->z = z; g->hx = x; g->hz = z; g->cd = 24 + srnd(24); g->dead_t = 0;
        n++;
    }
    return n;
}

void street_enter_district(int d)
{
    if (d < 0 || d >= N_DIST) d = 0;
    st_district = d;
    blood_n = 0; st_near_body = -1; st_near_buyer = -1; st_rec_on = 0; st_rec_prog = 0; st_gun_t = 0;
    spawn_district(d);
    life_say(DIST_NAME[d]);
}

static void wasted(float *px, float *pz, float *pyaw)
{
    if (street_job_active()) { job_retry_t = 220; }          /* first job: retry without a fine */
    else { money -= 50; if (money < 0) money = 0; }
    st_hp = st_maxhp; ec_heat = 0; st_heat_cd = HEAT_IDLE;
    spawn_district(st_district);
    st_rec_on = 0; st_rec_prog = 0; st_near_body = -1;
    *px = SAFE[st_district][0]; *pz = SAFE[st_district][1]; *pyaw = 180;
    st_px = *px; st_pz = *pz; st_pyaw = 180;
    card_kind = 1; card_t = 45;                     /* WASTED banner, 1.5 s */
    sfx(SFX_BAIL);
    game_save();
}

/* MS-28: the fallen crew member's death sound (one of 8, by his master). The body keeps the id: hold R on it
 * records this exact sound as a sample the studio can use in songs. */
static int16_t dsfx_work[DSFX_LEN];
static int8_t dsfx_pcm[DSFX_LEN] __attribute__((aligned(32)));
static void death_play(int id)
{
    if (id < 0 || id >= DSFX_N) id = 0;
    last_death_id = id;
    dsfx_render(id, dsfx_work, DSFX_LEN);
    for (int i = 0; i < DSFX_LEN; i++) {
        int v = dsfx_work[i] >> 8; if (v > 127) v = 127; if (v < -128) v = -128;
        dsfx_pcm[i] = (int8_t)v;
    }
    DC_FlushRange(dsfx_pcm, DSFX_LEN);
    soundPlaySample(dsfx_pcm, SoundFormat_8Bit, DSFX_LEN, DSFX_HZ, 112, 64, false, 0);
}

/* a gunshot: crew within 22 m hear it and chase; the world's people panic (world.c reads street_gunshot). */
static void street_gun_event(float x, float z)
{
    st_gun_x = x; st_gun_z = z; st_gun_t = 14;
    int d = st_district; if (d < 0 || d >= N_DIST) d = 0;
    for (int i = 0; i < N_ENEMY; i++) {
        Gang *g = &en[d][i]; if (!g->alive) continue;
        float dx = g->x - x, dz = g->z - z;
        if (dx * dx + dz * dz > 22.0f * 22.0f) continue;
        u8 st = gang_state[d][i];
        if (st == ST_GUARD || st == ST_CHASE || st == ST_ATTACK) gang_alert[d][i] = 420;
    }
}
int street_gunshot(float *x, float *z)
{
    if (st_gun_t <= 0) return 0;
    if (x) *x = st_gun_x; if (z) *z = st_gun_z;
    return 1;
}

/* a bullet ray: any wall between the muzzle and the target stops the shot */
static int shot_clear(float x0, float z0, float x1, float z1)
{
    if (!st_blocked) return 1;
    float dx = x1 - x0, dz = z1 - z0;
    int n = (int)(sqrtf(dx * dx + dz * dz) / 0.35f);
    for (int i = 1; i < n; i++) {
        float t = (float)i / (float)n;
        if (t > 0.90f) break;
        if (st_blocked(x0 + dx * t, z0 + dz * t)) return 0;
    }
    return 1;
}

static void start_reload(int w)
{
    if (w < 0 || w >= N_WEAP) return;
    if (!(st_have_mask & (1 << w)) || reload_cd > 0) return;
    if (st_clip[w] >= WPN[w].clip || st_ammo[w] <= 0) return;
    reload_cd = WPN[w].reload; reload_w = w;
    life_say("RELOADING. COVER YOURSELF.");
    sfx(SFX_UI);
}

static void reload_tick(void)
{
    if (reload_cd <= 0) return;
    reload_cd--;
    if (reload_cd > 0) return;
    int w = reload_w;
    if (w < 0 || w >= N_WEAP) return;
    int need = WPN[w].clip - st_clip[w];
    if (need > st_ammo[w]) need = st_ammo[w];
    if (need > 0) { st_clip[w] += need; st_ammo[w] -= need; sfx(SFX_TRICK); }
}

/* knocked-back velocity with wall sliding: the body slides, hits a wall, and stops */
static void gang_slide(int d, int i)
{
    Gang *g = &en[d][i];
    float vx = gang_vx[d][i], vz = gang_vz[d][i];
    if (fabsf(vx) + fabsf(vz) < 0.003f) { gang_vx[d][i] = gang_vz[d][i] = 0; return; }
    float nx = g->x + vx, nz = g->z + vz;
    if (nx < -34.0f) nx = -34.0f; else if (nx > 34.0f) nx = 34.0f;
    if (nz < -34.0f) nz = -34.0f; else if (nz > 34.0f) nz = 34.0f;
    if (!st_blocked || !st_blocked(nx, g->z)) g->x = nx; else vx = -vx * 0.30f;
    if (!st_blocked || !st_blocked(g->x, nz)) g->z = nz; else vz = -vz * 0.30f;
    float damp = g->alive ? 0.82f : 0.87f;
    gang_vx[d][i] = vx * damp; gang_vz[d][i] = vz * damp;
}

static void kill_enemy(Gang *g, int d)
{
    g->alive = 0; g->dead_t = 0;
    if (blood_n < N_BLOOD) { blood_x[blood_n] = g->x; blood_z[blood_n] = g->z; blood_n++; }
    st_kills++;
    int reward = 10 + srnd(11) + (g->leader ? 30 : 0);
    money += reward;
    street_heat_add(1);
    death_play(gang_die[d][(int)(g - &en[d][0])]);
    street_gun_event(g->x, g->z);
    sfx(g->leader ? SFX_HIT_HV : SFX_HIT);
    if (st_kills == 1) story_set("THE BLOOD", "HOLD R ON THE FRESH BODY. RECORD THE MURDER.", 150);
    if (g->leader) {
        int m = master_of(d, (int)(g - &en[d][0]));
        if (m >= 0 && !(ec_masters & (1 << m))) life_say("PRODUCER DOWN. HOLD R TO RECORD HIS VERSE.");
        else life_say("BODY DOWN. HOLD R TO RECORD THE MURDER.");
    } else life_say("BODY DOWN. HOLD R TO RECORD THE MURDER.");
    game_save();
}

static void street_fire(float px, float pz, float pyaw, int d);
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
    if (reload_cd > 0) return;
    int w = st_weapon;
    if (w < 0 || w >= N_WEAP) w = st_weapon = 0;
    if (!(st_have_mask & (1 << w))) w = st_weapon = 0;
    const WeaponDef *wd = &WPN[w];
    int rate = wd->rate; if (rate < 2) rate = 2;
    shoot_cd = rate;
    if (st_clip[w] <= 0) {
        if (st_ammo[w] > 0) { start_reload(w); return; }
        life_say("CLICK. NO AMMO.");
        sfx(SFX_UI);
        return;
    }
    st_clip[w]--;
    st_shots++;
    st_muzzle = 4;
    float fx = sinf(pyaw / 57.3f), fz = cosf(pyaw / 57.3f);
    st_muz_x = px + fx * 0.55f; st_muz_z = pz + fz * 0.55f;
    street_gun_event(px, pz);
    int hit_any = 0;
    float range2 = (float)wd->range * (float)wd->range;
    int np = wd->pellets; if (np < 1) np = 1;
    for (int p = 0; p < np; p++) {
        float ang = pyaw;
        if (wd->spread > 0.0f && (np == 1 || p > 0))
            ang += ((float)srnd(2001) - 1000.0f) / 1000.0f * wd->spread;
        float sx = sinf(ang / 57.3f), sz = cosf(ang / 57.3f);
        Gang *best = 0; float bd = 1e9f, bdist = 0;
        for (int i = 0; i < N_ENEMY; i++) {
            Gang *g = &en[d][i]; if (!g->alive) continue;
            float dx = g->x - px, dz = g->z - pz, d2 = dx * dx + dz * dz;
            if (d2 > range2) continue;
            float dd = sqrtf(d2); if (dd < 0.05f) dd = 0.05f;
            float cone = np > 1 ? 0.78f : 0.86f;
            if ((dx * sx + dz * sz) / dd < cone) continue;
            if (dd < bd && shot_clear(px, pz, g->x, g->z)) { bd = dd; best = g; bdist = dd; }
        }
        if (!best) {
            if (st_blocked) {                         /* wall impact spark */
                for (float t = 0.4f; t < (float)wd->range; t += 0.4f) {
                    float wx = px + sx * t, wz = pz + sz * t;
                    if (st_blocked(wx, wz)) { st_wall_x = wx; st_wall_z = wz; st_wall_t = 4; break; }
                }
            }
            continue;
        }
        int dmg = wd->dmg;
        if (w == 1) { if (bdist > 9.0f) dmg = dmg * 2 / 3; else if (bdist > 5.0f) dmg = dmg * 5 / 6; }
        if (w == 0 && srnd(100) < 10) dmg *= 2;
        best->hp -= dmg;
        float kx = (best->x - px) / bdist, kz = (best->z - pz) / bdist;
        float imp = w == 1 ? 0.030f : (w == 2 ? 0.012f : 0.020f);
        if (best->hp <= 0) imp *= w == 1 ? 1.9f : 1.35f;   /* the killing round shoves the body; a recording stays in reach */
        int gi = (int)(best - &en[d][0]);
        gang_vx[d][gi] += kx * imp; gang_vz[d][gi] += kz * imp;
        st_hits++; hit_any = 1; st_hit_t = 9;
        st_fx_x = best->x; st_fx_z = best->z; st_fx_t = 5;
        if (best->hp <= 0) kill_enemy(best, d);
    }
    if (hit_any) st_fx_t = 5;
    sfx(w == 1 ? SFX_SLAM : SFX_GUN);
}

/* the camera is on the body and there is a fresh sample: work out what the deck hears and bank the master */
static void finish_record(int d, int idx)
{
    Gang *g = &en[d][idx];
    int val = 1;
    if (econ_has(EC_GEAR_MIC)) val++;
    int m = master_of(d, idx);
    if (m >= 0) val++;                                         /* the producer's last verse */
    for (int i = 0; i < N_ENEMY; i++) {
        if (i == idx) continue;
        Gang *o = &en[d][i];
        if (!body_fresh(d, i)) continue;
        float dx = o->x - g->x, dz = o->z - g->z;
        if (dx * dx + dz * dz <= 100.0f) { val++; break; }     /* another shot still ringing */
    }
    if (ec_heat >= 2) val++;
    float bd = 1e9f;
    for (int k = 0; k < 2; k++) { float dx = g->x - st_buy_x[d][k], dz = g->z - st_buy_z[d][k]; float q = dx * dx + dz * dz; if (q < bd) bd = q; }
    if (bd <= 64.0f) val++;                                    /* by a boombox on the corner */
    int pyramid = (d == 6 && g->z < -8.0f);                    /* the Pyramid hum: any body cut near the arena */
    if (pyramid) val += 2;
    if (val > 9) val = 9;
    /* a producer's body gives his last verse (the master); a guard's body gives the death sound he made (MS-28) */
    int kind = (m >= 0) ? EC_SAMPLE_VERSE : EC_SAMPLE_GRUNT + (gang_die[d][idx] % EC_SAMPLE_NDEATH);
    if (pyramid && m < 0) kind = EC_SAMPLE_PYRAMID;
    econ_record(kind, val);
    gang_recorded[d][idx] = 1;
    /* the body also gives up rounds: the ritual never stalls empty-handed */
    st_ammo[0] += 6; if (st_ammo[0] > WPN[0].ammo_max) st_ammo[0] = WPN[0].ammo_max;
    if (st_have_mask & 2) { st_ammo[1] += 4; if (st_ammo[1] > WPN[1].ammo_max) st_ammo[1] = WPN[1].ammo_max; }
    if (st_have_mask & 4) { st_ammo[2] += 10; if (st_ammo[2] > WPN[2].ammo_max) st_ammo[2] = WPN[2].ammo_max; }
    char b[64];
    int gun = 0;
    if (m >= 0 && !(ec_masters & (1 << m))) {
        ec_masters |= 1 << m;
        int n = econ_masters_count();
        if (n == 1 && !(st_have_mask & 2)) {      /* first producer: his shotgun */
            st_have_mask |= 2; st_clip[1] = WPN[1].clip; st_ammo[1] = 18; st_weapon = 1; gun = 1;
        }
        if (n == 4 && !(st_have_mask & 4)) {      /* fourth producer: his SMG */
            st_have_mask |= 4; st_clip[2] = WPN[2].clip; st_ammo[2] = 75; st_weapon = 2; gun = 4;
        }
        reload_cd = 0;
        if (ec_masters == 0xff) {
            story_set("ALL EIGHT TAPES", "GO TO THE RIVERSIDE WAREHOUSE. THE LAST PRESSING WAITS.", 280);
            sfx(SFX_CROWD);
        } else {
            char hb[24], lb[64];
            snprintf(hb, sizeof hb, "TAPE %d OF 8", n);
            snprintf(lb, sizeof lb, "%s - %s", MASTERS[m].shortn, MASTERS[m].tape);
            story_set(hb, lb, 130);
            sfx(SFX_TAPE);
        }
        if (gun == 1) snprintf(b, sizeof b, "MASTER 1/8. SHOTGUN TAKEN. L TO SWITCH.");
        else if (gun == 4) snprintf(b, sizeof b, "MASTER 4/8. SMG TAKEN. L TO SWITCH.");
        else if (ec_masters == 0xff) snprintf(b, sizeof b, "ALL 8 MASTERS. RIVERSIDE WAREHOUSE IS OPEN.");
        else snprintf(b, sizeof b, "MASTER %d/8: %s", n, MASTERS[m].shortn);
    } else {
        if (pyramid) snprintf(b, sizeof b, "SAMPLE: PYRAMID HUM x%d", val);
        else snprintf(b, sizeof b, "SAMPLE: %s x%d", econ_sample_name(kind), val);
        sfx(SFX_TAPE);
    }
    life_say(b);
    st_rec_on = 0; st_rec_prog = 0;
    game_save();
}

static void sell_here(int d)
{
    int was = 0;
    int cash = econ_sell(d, &was);
    if (cash < 0) { life_say("NO DUBS. PRESS THEM AT THE TAPE LAB."); sfx(SFX_BELL); return; }
    money += cash;
    st_fear_cd[d] = FEAR_IDLE;
    if (!first_job_done) { first_job_done = 1; payout_t = 230; payout_cash = cash; job_retry_t = 0; sfx(SFX_OK); }
    if (was) {
        if (!story_fear_seen) {
            story_fear_seen = 1;
            story_set("THE FEAR", "THE BLOCK HEARS IT. FEAR FEEDS THE SIGIL.", 130);
        }
        char b[64]; snprintf(b, sizeof b, "CURSED DUB SOLD $%d. FEAR %d.", cash, ec_fear[d]);
        life_say(b);
    } else {
        char b[48]; snprintf(b, sizeof b, "PLAIN DUB SOLD $%d.", cash); life_say(b);
    }
    sfx(SFX_COIN);
    game_save();
}

static void cycle_weapon(void)
{
    for (int k = 1; k <= N_WEAP; k++) {
        int w = (st_weapon + k) % N_WEAP;
        if (st_have_mask & (1 << w)) { st_weapon = w; reload_cd = 0; sfx(SFX_UI); return; }
    }
}

int street_fear(int d) { if (d < 0 || d >= N_DIST) d = 0; return ec_fear[d]; }
int street_district(void) { return st_district; }
int street_job_active(void) { return !first_job_done && world_ending == 0; }
int street_hit_mark(void) { return st_hit_t; }
int street_reload_pct(void) { int w = st_weapon; if (w < 0 || w >= N_WEAP || reload_cd <= 0 || reload_w != w) return 0; int r = WPN[w].reload; return r > 0 ? 100 - reload_cd * 100 / r : 100; }
int street_club_shows(void) { return club_shows; }
int street_hp(void) { return st_hp; }
int street_maxhp_val(void) { return st_maxhp; }
const char *street_weapon_short(void) { int w = st_weapon; if (w < 0 || w >= N_WEAP) w = 0; return WSHORT[w]; }
const char *street_weapon_status(char *out, int n)
{
    int w = st_weapon; if (w < 0 || w >= N_WEAP || !(st_have_mask & (1 << w))) w = 0;
    if (reload_cd > 0 && reload_w == w) {
        int r = WPN[w].reload; int pct = r > 0 ? 100 - reload_cd * 100 / r : 100;
        snprintf(out, n, "RELOAD %d%%", pct);
    } else snprintf(out, n, "%s %d/%d", WSHORT[w], st_clip[w], st_ammo[w]);
    return out;
}
void street_hurt(int dmg) { if (dmg > 0) { st_hp -= dmg; if (st_hp < 1) st_hp = 1; } }
const char *street_club_show_complete(int venue)
{
    static char msg[150];
    if (venue < 0 || venue > 2) venue = 0;
    club_shows |= 1 << venue;
    int d = st_district; if (d < 0 || d >= N_DIST) d = 0;
    if (ec_fear[d] < 5) econ_set_fear(d, ec_fear[d] + 1);
    int m = -1; for (int i = 0; i < 8; i++) if (!(ec_masters & (1 << i))) { m = i; break; }
    if (m >= 0) snprintf(msg, sizeof msg, "SHOW NIGHT DONE. FEAR UP. RUMOUR: %s HOLDS TAPE %d IN %s.", MASTERS[m].prod, m + 1, DIST_NAME[MASTERS[m].dist]);
    else snprintf(msg, sizeof msg, "ALL THREE CLUBS HAVE HEARD YOU. THE RIVERSIDE WAREHOUSE WAITS.");
    game_save();
    return msg;
}
void street_payout_draw(u16 *fb)
{
    if (payout_t <= 0) return;
    char b[64];
    fill_rect(fb, 12, 48, 244, 140, RGB15(2, 2, 4));
    fill_rect(fb, 12, 48, 244, 50, RGB15(31, 24, 8)); fill_rect(fb, 12, 138, 244, 140, RGB15(31, 24, 8));
    draw_text_c(fb, font_ui_bin, 128, 62, "FIRST DUB SOLD", RGB15(31, 26, 8));
    snprintf(b, sizeof b, "+$%d", payout_cash); draw_text_c(fb, font_big_bin, 128, 84, b, RGB15(10, 30, 14));
    draw_text_c(fb, font_ui_bin, 128, 114, "THE BLOCK HEARS IT. THE LOOP IS YOURS.", RGB15(24, 25, 31));
}
void street_heal(void) { st_hp = st_maxhp; }
int street_rec_on(void) { return st_rec_on; }
int street_near_body(void) { return st_near_body; }
int street_heat(void) { return ec_heat; }
void street_heat_add(int n) { econ_heat_add(n); if (n > 0) st_heat_cd = HEAT_IDLE; }
void street_heat_keep(void) { st_heat_cd = HEAT_IDLE; }
/* the GTA waypoint target: nearest live producer leader (1), else nearest live crew member (5), else 0 */
/* the GTA waypoint target: nearest live producer leader (1) whose master is not yet taken, else the
 * nearest live crew member of an uncaptured master (5), else 0 (this block is done; world.c picks the desk/road) */
int street_gang_target(float px, float pz, float *x, float *z)
{
    int d = st_district; if (d < 0 || d >= N_DIST) d = 0;
    for (int pass = 0; pass < 2; pass++) {
        float bd = 1e9f; int bi = -1;
        for (int i = 0; i < N_ENEMY; i++) {
            Gang *g = &en[d][i];
            int is_leader = g->leader != 0;
            if (!g->alive || (pass == 0) != is_leader) continue;
            int m = master_for_row(d, i);            /* the master this producer or his guard belongs to */
            if (ec_masters & (1 << m)) continue;     /* already recorded: not a target any more */
            float dx = g->x - px, dz = g->z - pz, q = dx * dx + dz * dz;
            if (q < bd) { bd = q; bi = i; }
        }
        if (bi >= 0) {
            if (x) *x = en[d][bi].x;
            if (z) *z = en[d][bi].z;
            return en[d][bi].leader ? 1 : 5;
        }
    }
    return 0;
}
/* the nearest unrecorded fresh body whose master is still uncaptured: the ritual's next recording */
int street_fresh_body(float px, float pz, float *x, float *z)
{
    int d = st_district; if (d < 0 || d >= N_DIST) d = 0;
    float bd = 1e9f; int bi = -1;
    for (int i = 0; i < N_ENEMY; i++) {
        Gang *g = &en[d][i]; if (!body_fresh(d, i)) continue;
        int m = master_for_row(d, i);
        if (ec_masters & (1 << m)) continue;
        float dx = g->x - px, dz = g->z - pz, q = dx * dx + dz * dz;
        if (q < bd) { bd = q; bi = i; }
    }
    if (bi < 0) return 0;
    if (x) *x = en[d][bi].x;
    if (z) *z = en[d][bi].z;
    return 1;
}
int street_story_step(void) { return st_story_step; }
int street_story_master(void) { return st_story_master; }
static void story_progress(int d)
{
    st_story_step = 0; st_story_master = -1;
    if (ec_masters == 0xff) { st_story_step = 4; return; }
    int m = -1;
    for (int i = 0; i < 8; i++) if (MASTERS[i].dist == d && !(ec_masters & (1 << i))) { m = i; break; }
    if (m < 0) for (int i = 0; i < 8; i++) if (!(ec_masters & (1 << i))) { m = i; break; }
    st_story_master = m;
    if (ec_sample_val > 0) { st_story_step = 2; return; }
    if (ec_plain + ec_cursed > 0) { st_story_step = 3; return; }
    if (street_fresh_body(st_px, st_pz, 0, 0)) { st_story_step = 1; return; }
    st_story_step = 0;
}
/* GTA: a moving car hurts the crew too. Returns how many were hit; a kill goes through kill_enemy
 * (body stays fresh for the recorder, +1 HEAT, reward). A slow tap hurts; 0.42 m/frame kills a guard and
 * hurts a leader; top speed with the CAR gear (0.56) kills a leader on the first hit. */
int street_car_hit(float x, float z, float speed)
{
    int d = st_district; if (d < 0 || d >= N_DIST) d = 0;
    float sp = fabsf(speed); if (sp < 0.06f) return 0;
    int n = 0;
    for (int i = 0; i < N_ENEMY; i++) {
        Gang *g = &en[d][i]; if (!g->alive) continue;
        float dx = g->x - x, dz = g->z - z;
        if (dx * dx + dz * dz > 5.0f) continue;      /* the bonnet and wings of the car */
        float dd = sqrtf(dx * dx + dz * dz);
        if (dd > 0.05f) { int gi = (int)(g - &en[d][0]); gang_vx[d][gi] += dx / dd * (0.10f + sp * 0.5f); gang_vz[d][gi] += dz / dd * (0.10f + sp * 0.5f); }
        g->hp -= (int)(sp * 150.0f) + 30;
        if (g->hp <= 0) kill_enemy(g, d);
        else life_say("YOU RAN A CREW MEMBER DOWN. HE IS HURT.");
        n++;
    }
    return n;
}

void street_update(u32 kd, u32 kh, float *px, float *pz, float *pyaw, int d, int can_act, int in_car,
                   int (*blocked)(float, float))
{
    if (d < 0 || d >= N_DIST) d = 0;
    st_district = d; st_px = *px; st_pz = *pz; st_pyaw = *pyaw;
    st_blocked = blocked;
    reload_tick();
    if (card_t > 0) card_t--;
    if (payout_t > 0) payout_t--;
    if (job_retry_t > 0) job_retry_t--;
    if (st_hit_t > 0) st_hit_t--;
    if (story_t > 0) { if (kd & (KEY_START | KEY_B | KEY_A)) story_t = 0; else story_t--; }
    if (shoot_cd > 0) shoot_cd--;
    if (st_fx_t > 0) st_fx_t--;
    if (st_wall_t > 0) st_wall_t--;
    if (st_muzzle > 0) st_muzzle--;
    if (st_gun_t > 0) st_gun_t--;
    if (world_ending != 2) {                                    /* KEEP ending: the heat and full FEAR stay awake */
        if (--st_heat_cd <= 0) { st_heat_cd = HEAT_IDLE; econ_heat_decay(); }
        for (int q = 0; q < N_DIST; q++) {
            if (--st_fear_cd[q] <= 0) { st_fear_cd[q] = FEAR_IDLE; econ_fear_decay(q); }
        }
    } else st_heat_cd = HEAT_IDLE;

    st_near_body = -1; st_near_buyer = -1;
    if (can_act && !in_car) {
        /* nearest fresh body within 1.6 m */
        float bd = 1.6f * 1.6f;
        for (int i = 0; i < N_ENEMY; i++) {
            Gang *g = &en[d][i];
            if (!body_fresh(d, i)) continue;
            float dx = g->x - *px, dz = g->z - *pz, q = dx * dx + dz * dz;
            if (q < bd) { bd = q; st_near_body = i; }
        }
        /* nearest corner buyer within 2.0 m */
        for (int k = 0; k < 2; k++) {
            float dx = st_buy_x[d][k] - *px, dz = st_buy_z[d][k] - *pz;
            if (dx * dx + dz * dz < 4.0f) st_near_buyer = k;
        }
        if (st_near_body >= 0) {
            for (int i = 0; i < N_ENEMY; i++) { if (body_fresh(d, i)) st_fear_cd[d] = FEAR_IDLE; }
        }
        /* body collision: living crew cannot stand inside the player */
        for (int i = 0; i < N_ENEMY; i++) {
            Gang *g = &en[d][i]; if (!g->alive) continue;
            float dx = *px - g->x, dz = *pz - g->z, q = dx * dx + dz * dz;
            if (q >= 0.36f * 0.36f) continue;
            float dd = sqrtf(q);
            if (dd < 0.001f) { dx = 1; dz = 0; } else { dx /= dd; dz /= dd; }
            float nx = *px + dx * 0.07f, nz = *pz + dz * 0.07f;
            if (!blocked || !blocked(nx, *pz)) *px = nx;
            if (!blocked || !blocked(*px, nz)) *pz = nz;
        }
        st_px = *px; st_pz = *pz;
        if (kd & KEY_L) cycle_weapon();
        if (kd & KEY_X) start_reload(st_weapon);
        int r_held = (kh & KEY_R) != 0 || (kd & KEY_Y) != 0;
        int r_down = (kd & KEY_R) != 0 || (kd & KEY_Y) != 0;
        if (st_near_body >= 0 && (kh & KEY_R)) {           /* HOLD R: RECORD */
            st_rec_on = 1; st_rec_prog++;
            if (st_rec_prog >= REC_FRAMES) finish_record(d, st_near_body);
        } else {
            st_rec_on = 0; st_rec_prog = 0;
            int wa = st_weapon; if (wa < 0 || wa >= N_WEAP) wa = 0;
            int want = WPN[wa].fullauto ? r_held : r_down;   /* pistol/shotgun are semi-auto, SMG is full-auto */
            if (want && shoot_cd <= 0 && reload_cd <= 0) street_fire(*px, *pz, *pyaw, d);
        }
        if (st_near_buyer >= 0 && (kd & KEY_A)) sell_here(d);
    } else { st_rec_on = 0; st_rec_prog = 0; }

    /* gang AI (MS-28): guard -> chase -> attack (his master's gun or a fist), the guard flees when his producer
     * falls and then cowers (GTA flee/cower); gunfire within 22 m wakes every crew in the block. */
    for (int i = 0; i < N_ENEMY; i++) {
        Gang *g = &en[d][i];
        if (!g->alive) {
            gang_slide(d, i);                           /* the body slides on the asphalt and stops at a wall */
            g->dead_t++;
            if (g->dead_t > 1200) {
                float hx = g->hx - *px, hz = g->hz - *pz;
                if (hx * hx + hz * hz > 64.0f) {
                    int cm = master_for_row(d, i);
                    g->x = g->hx; g->z = g->hz; g->hp = g->maxhp; g->alive = 1; g->dead_t = 0; g->cd = 60;
                    gang_vx[d][i] = gang_vz[d][i] = 0; gang_recorded[d][i] = 0;
                    gang_state[d][i] = ST_GUARD; gang_alert[d][i] = 0; gang_shot[d][i] = 0;
                    gang_die[d][i] = (u8)cm; gang_wep[d][i] = MWEP[cm];
                }
            }
            continue;
        }
        if (gang_shot[d][i] > 0) gang_shot[d][i]--;
        if (gang_alert[d][i] > 0) gang_alert[d][i]--;
        gang_slide(d, i);                               /* knockback moves a living crew member too */
        float dx = *px - g->x, dz = *pz - g->z;
        float dist = sqrtf(dx * dx + dz * dz);
        if (!can_act || in_car) { g->speed = 0; continue; }
        if (dist < 0.05f) dist = 0.05f;
        u8 st = gang_state[d][i];
        if (!g->leader) {
            Gang *ld = &en[d][i >= 2 ? 2 : 0];
            if (!ld->alive && st != ST_FLEE && st != ST_COWER) { gang_state[d][i] = st = ST_FLEE; gang_alert[d][i] = 300; }
            else if (ld->alive && st == ST_COWER) { gang_state[d][i] = st = ST_GUARD; }
        }
        if (st == ST_GUARD && (dist < 15.0f || gang_alert[d][i] > 0)) { gang_state[d][i] = st = ST_CHASE; }
        if (st == ST_CHASE && dist < 11.0f) { gang_state[d][i] = st = ST_ATTACK; }
        if (st == ST_ATTACK && dist > 15.0f && gang_alert[d][i] == 0) { gang_state[d][i] = st = ST_CHASE; }
        if (st == ST_CHASE && dist > 15.0f && gang_alert[d][i] == 0) { gang_state[d][i] = st = ST_GUARD; }   /* lost you: back to his corner */
        g->yaw = atan2f(dx, dz) * 57.3f;
        g->speed = 0;
        if (st == ST_FLEE) {
            float ax = -dx / dist, az = -dz / dist;
            float nx = g->x + ax * 0.050f, nz = g->z + az * 0.050f;
            if (nx < -34.0f) nx = -34.0f; else if (nx > 34.0f) nx = 34.0f;
            if (nz < -34.0f) nz = -34.0f; else if (nz > 34.0f) nz = 34.0f;
            if (!blocked || !blocked(nx, nz)) { g->x = nx; g->z = nz; g->speed = 0.050f; g->walk += 0.45f; g->yaw = atan2f(ax, az) * 57.3f; }
            if (gang_alert[d][i] == 0) { gang_state[d][i] = st = ST_COWER; g->speed = 0; }
        } else if (st == ST_COWER) {
            g->speed = 0;
        } else if (st == ST_GUARD) {
            float hx = g->hx - g->x, hz = g->hz - g->z, hd = sqrtf(hx * hx + hz * hz);
            if (hd > 0.6f) {
                float nx = g->x + hx / hd * 0.022f, nz = g->z + hz / hd * 0.022f;
                if (!blocked || !blocked(nx, nz)) { g->x = nx; g->z = nz; g->walk += 0.18f; g->speed = 0.022f; }
            }
        } else {   /* CHASE or ATTACK: close in, hold 2.4-4.6 m, shoot from the gun's range */
            float nx = g->x, nz = g->z;
            if (dist > 4.6f) {
                float sp = g->leader ? 0.030f : 0.034f;
                nx += dx / dist * sp; nz += dz / dist * sp; g->speed = sp;
            } else if (dist < 2.4f) {
                nx -= dx / dist * 0.025f; nz -= dz / dist * 0.025f; g->speed = 0.02f;
            } else {
                nx += -dz / dist * 0.018f * ((i & 1) ? 1.0f : -1.0f); nz += dx / dist * 0.018f * ((i & 1) ? 1.0f : -1.0f); g->speed = 0.015f;
            }
            if (g->speed > 0.001f) g->walk += g->speed * 9.0f;
            if (!blocked || !blocked(nx, nz)) { g->x = nx; g->z = nz; }
            if (st == ST_ATTACK && --g->cd <= 0) {
                int w = gang_wep[d][i]; if (w <= CW_FIST || w >= CW_N) w = CW_PISTOL;
                if (dist < 1.8f) {
                    g->cd = 42 + srnd(22);
                    st_hp -= g->leader ? 9 : 7; sfx(SFX_HIT);
                    if (st_hp <= 0) { wasted(px, pz, pyaw); return; }
                } else if (dist <= CWR[w]) {
                    g->cd = CWPN[w].rate + srnd(22) - ec_heat * 2; if (g->cd < 12) g->cd = 12;
                    int acc = CWPN[w].acc - (int)(dist * CWPN[w].fall) + (g->leader ? 8 : 0);
                    if (acc < 6) acc = 6; if (acc > 92) acc = 92;
                    gang_shot[d][i] = 5; st_crew_shots++;
                    street_gun_event(g->x, g->z);
                    sfx(SFX_GUN);
                    if (srnd(100) < acc) {
                        st_hp -= CWPN[w].dmg + (g->leader ? 2 : 0) + srnd(2);
                        if (st_hp <= 0) { wasted(px, pz, pyaw); return; }
                    }
                } else g->cd = 12;
            }
        }
    }

    /* the studio press returns to the street with a new dub: show the ritual's third stage once */
    if (last_sample_val > 0 && ec_sample_val == 0 && ec_plain + ec_cursed > 0 && !story_press_seen) {
        story_press_seen = 1;
        story_set("THE PRESSING", "A CURSED DUB IS BORN. SELL IT ON THE CORNER.", 140);
    }
    last_sample_val = ec_sample_val;
    story_progress(d);
}

int street_overlay(void) { return card_t > 0 || story_t > 0; }
int street_spot_pos(int d, float *x, float *z)
{
    if (d < 0 || d >= N_DIST) return 0;
    *x = st_buy_x[d][0]; *z = st_buy_z[d][0];
    return 1;
}

void street_overlay_draw(u16 *fb)
{
    if (card_t <= 0) {
        if (story_t <= 0) return;
        /* the ritual card: the lore is real, and each stage names the next act */
        for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(7 + y / 48, 1, 4 + y / 40));
        for (int i = 0; i < 7; i++) { int y = (int)((frame * 29 + i * 53) % 176) + 6; fill_rect(fb, 0, y, 256, y + 1, RGB15(10, 4, 8)); }
        fill_rect(fb, 0, 26, 256, 28, RGB15(29, 23, 7));
        fill_rect(fb, 0, 132, 256, 134, RGB15(29, 23, 7));
        draw_text(fb, font_ui_bin, 8, 8, "PLAY >", RGB15(31, 10, 12));
        draw_text(fb, font_ui_bin, 182, 8, "SIGIL RITUAL", RGB15(20, 21, 27));
        draw_text_c(fb, font_ui_bin, 128, 42, "THE LORE IS REAL", RGB15(31, 12, 18));
        draw_text_fit(fb, font_big_bin, 128, 64, story_head, RGB15(31, 26, 8), 236);
        draw_text_fit(fb, font_ui_bin, 128, 98, story_line, RGB15(31, 31, 31), 236);
        draw_text_c(fb, font_ui_bin, 128, 118, "SUMMON THE DEVIL. BECOME THE KING.", RGB15(22, 23, 28));
        fill_rect(fb, 0, 168, 256, 192, RGB15(2, 2, 5));
        fill_rect(fb, 0, 168, 256, 170, RGB15(29, 23, 7));
        draw_text_c(fb, font_ui_bin, 128, 176, "B: SKIP", RGB15(20, 21, 27));
        return;
    }
    if (card_t > 43) { fill_rect(fb, 0, 0, 256, 192, RGB15(31, 31, 31)); return; }
    int wz = card_kind == 1;
    for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, wz ? RGB15(8 + y / 64, 2, 3 + y / 96) : RGB15(2, 3 + y / 80, 8 + y / 40));
    for (int i = 0; i < 9; i++) { int y = (int)((frame * 31 + i * 47) % 176) + 6; fill_rect(fb, 0, y, 256, y + 1, RGB15(10, 8, 12)); }
    fill_rect(fb, 0, 26, 256, 28, RGB15(29, 23, 7));
    fill_rect(fb, 0, 132, 256, 134, RGB15(29, 23, 7));
    draw_text(fb, font_ui_bin, 8, 8, "PLAY >", RGB15(31, 10, 12));
    draw_text(fb, font_ui_bin, 196, 8, "SP 00:00", RGB15(20, 21, 27));
    draw_text_c(fb, font_big_bin, 129, 61, wz ? "WASTED" : "BUSTED", RGB15(0, 0, 0));
    draw_text_c(fb, font_big_bin, 128, 60, wz ? "WASTED" : "BUSTED", wz ? RGB15(31, 5, 7) : RGB15(10, 20, 31));
    fill_rect(fb, 78, 82, 178, 83, RGB15(29, 23, 7));
    draw_text_c(fb, font_ui_bin, 128, 94, wz ? "THE BLOCK TAKES $50" : "MPD RAN YOUR NAME. FINE PAID.", RGB15(31, 31, 31));
    draw_text_c(fb, font_ui_bin, 128, 110, wz ? "YOU WAKE UP AT THE CORNER" : "HEAT OFF. KEEP CLEAN.", RGB15(22, 23, 28));
    fill_rect(fb, 0, 168, 256, 192, RGB15(2, 2, 5));
    fill_rect(fb, 0, 168, 256, 169, RGB15(29, 23, 7));
    draw_text_c(fb, font_ui_bin, 128, 176, "NORTH MEMPHIS 1997", RGB15(20, 21, 27));
}

/* the MPD patrol stops you when the heat is up: $25 a star, heat cleared. */
int street_cop_stop(void)
{
    if (ec_heat < 2) return 0;
    int fine = 25 * ec_heat;
    if (street_job_active()) { fine = 0; job_retry_t = 220; }   /* first job: free retry, keep the bag */
    if (money >= fine) money -= fine; else money = 0;
    ec_heat = 0; st_heat_cd = HEAT_IDLE;
    st_busted++; card_kind = 2; card_t = 40;
    sfx(SFX_BELL); game_save();
    return 1;
}

/* ---- 3D: blood, bodies, crews, corner buyers and their boomboxes -------------------------------- */
static int cw_to_wpn(int cw) { return cw == CW_PISTOL ? 0 : cw == CW_SHOTGUN ? 1 : cw == CW_SMG ? 2 : -1; }
/* a visible gun in a hand, built from the same metred boxes as the street: local +z is forward */
static void gun_model(float x, float z, float yaw, int w, int muzzle)
{
    if (w < 0 || w >= N_WEAP) return;
    glPushMatrix();
    glTranslatef(x * SC, 1.42f * SC, z * SC);
    glRotateY(yaw);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(29));
    if (w == 1) {
        box(-0.045f, -0.035f, -0.20f, 0.045f, 0.055f, 0.16f, 96, 58, 28);     /* wood stock */
        box(-0.035f, 0.01f, 0.16f, 0.035f, 0.060f, 0.90f, 44, 46, 54);         /* long barrel */
        box(-0.038f, -0.025f, 0.30f, 0.038f, 0.012f, 0.62f, 70, 48, 26);       /* pump */
        if (muzzle) box(-0.10f, -0.06f, 0.92f, 0.10f, 0.12f, 1.02f, 255, 224, 120);
    } else if (w == 2) {
        box(-0.05f, -0.03f, 0.02f, 0.05f, 0.075f, 0.46f, 42, 44, 52);          /* SMG body */
        box(-0.028f, -0.005f, 0.46f, 0.028f, 0.045f, 0.66f, 30, 32, 38);       /* barrel */
        box(-0.028f, -0.16f, 0.20f, 0.028f, -0.03f, 0.34f, 34, 36, 42);        /* magazine */
        if (muzzle) box(-0.085f, -0.04f, 0.68f, 0.085f, 0.10f, 0.78f, 255, 214, 110);
    } else {
        box(-0.038f, 0.025f, 0.06f, 0.038f, 0.105f, 0.56f, 152, 158, 176);     /* bright steel slide */
        box(-0.042f, -0.035f, 0.04f, 0.042f, 0.055f, 0.31f, 88, 92, 108);      /* frame */
        box(-0.038f, -0.20f, -0.05f, 0.038f, 0.02f, 0.10f, 82, 56, 36);        /* wood grip */
        if (muzzle) box(-0.12f, -0.08f, 0.58f, 0.12f, 0.17f, 0.74f, 255, 242, 174);
    }
    glPopMatrix(1);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(26));
}
void street_player_gun_draw(float px, float pz, float pyaw)
{
    int w = st_weapon; if (w < 0 || w >= N_WEAP || !(st_have_mask & (1 << w))) w = 0;
    float s = sinf(pyaw / 57.3f), c = cosf(pyaw / 57.3f);
    gun_model(px + s * 0.42f - c * 0.22f, pz + c * 0.42f + s * 0.22f, pyaw, w, st_muzzle > 0 && reload_cd <= 0);
}

static void enemy_pose(Pose *p, float walk, float speed, int mode, int dead_t)
{
    memset(p, 0, sizeof *p);
    if (mode == 1) {                 /* dead: hold the standing pose, then fall flat over 16 frames */
        Pose lying; memset(&lying, 0, sizeof lying);
        lying.py = -MAT_Y - 0.72f;
        lying.sh[0] = lying.sh[1] = 150; lying.roll[0] = lying.roll[1] = 20; lying.el[0] = lying.el[1] = 8;
        lying.kn[0] = lying.kn[1] = 4; lying.head = 12;
        if (dead_t < 16) {
            Pose stand; enemy_pose(&stand, 0, 0, 0, 0);
            pose_lerp(p, &stand, &lying, (float)dead_t / 16.0f);
        } else *p = lying;
        return;
    }
    if (mode == 2) {                 /* cower: crouched, arms up over the head */
        p->py = -MAT_Y - 0.34f;
        p->torso = 26; p->head = -18;
        p->sh[0] = p->sh[1] = 150; p->roll[0] = p->roll[1] = 28; p->el[0] = p->el[1] = 128;
        p->kn[0] = p->kn[1] = 62; p->hip[0] = p->hip[1] = 40;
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

    /* blood pools under the bodies */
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

    /* the two corner buyers with their boomboxes: the sell spots (green on the map) */
    for (int k = 0; k < 2; k++) {
        float bx = st_buy_x[d][k], bz = st_buy_z[d][k];
        float dx = bx - camx, dz = bz - camz;
        if (dx * dx + dz * dz > 900.0f || !in_view2(dx, dz, scy, ccy, 2.0f)) continue;
        glPushMatrix();
        glTranslatef(bx * SC, 0, bz * SC);
        box(-0.30f, 0.02f, -0.16f, 0.30f, 0.34f, 0.16f, 30, 30, 36);
        box(-0.24f, 0.10f, -0.18f, -0.06f, 0.28f, -0.16f, 176, 44, 44);
        box(0.06f, 0.10f, -0.18f, 0.24f, 0.28f, -0.16f, 176, 44, 44);
        box(-0.12f, 0.30f, -0.04f, 0.12f, 0.36f, 0.04f, 220, 200, 140);
        glPopMatrix(1);
        if (k == 1) continue;
        float ddx = bx - px, ddz = bz - pz, dd2 = ddx * ddx + ddz * ddz;
        if (dd2 < 0.04f) continue;
        Pose bp; memset(&bp, 0, sizeof bp);
        float bob = sinf(frame * 0.05f + k * 2.1f);
        bp.sh[0] = bp.sh[1] = 34; bp.el[0] = bp.el[1] = 112; bp.roll[0] = bp.roll[1] = 40;
        bp.kn[0] = bp.kn[1] = 6; bp.head = bob * 5.0f; bp.torso = bob * 2.0f; bp.py = -MAT_Y;
        wr_lod = 1;
        draw_wrestler(&blook[d], bx, bz, 150.0f + k * 70.0f, &bp, 20);
        wr_lod = 0;
    }

    /* producers, crews and the bodies (bodies stay a while so the player can record) */
    for (int i = 0; i < N_ENEMY; i++) {
        Gang *g = &en[d][i];
        int down = 0, cower = 0;
        if (!g->alive) {
            if (g->dead_t > 1000) continue;
            down = 1;
        } else if (gang_state[d][i] == ST_COWER) cower = 1;
        float dx = g->x - camx, dz = g->z - camz;
        if (dx * dx + dz * dz > 484.0f || !in_view2(dx, dz, scy, ccy, 1.5f)) continue;
        float ddx = g->x - px, ddz = g->z - pz, dd2 = ddx * ddx + ddz * ddz;
        if (dd2 < 0.04f) continue;
        Pose gp;
        if (down) enemy_pose(&gp, 0, 0, 1, g->dead_t);
        else if (cower) enemy_pose(&gp, g->walk, g->speed, 2, 0);
        else enemy_pose(&gp, g->walk, g->speed, 0, 0);
        wr_lod = dd2 > 64.0f ? 2 : 1;
        draw_wrestler(&glook[d], g->x, g->z, g->yaw, &gp, 18 + (i & 7));
        wr_lod = 0;
        if (!down) {                  /* every living crew member carries his gun in his hand */
            int gw = cw_to_wpn(gang_wep[d][i]);
            if (gw >= 0) {
                float sy = sinf(g->yaw / 57.3f), cy = cosf(g->yaw / 57.3f);
                gun_model(g->x + sy * 0.28f + cy * 0.20f, g->z + cy * 0.28f - sy * 0.20f, g->yaw, gw, gang_shot[d][i] > 0);
            }
        }
    }

    /* the recording reel: a cold ring of light over a fresh body while the deck rolls */
    if (st_rec_on && st_near_body >= 0) {
        Gang *g = &en[d][st_near_body];
        glPushMatrix();
        glTranslatef(g->x * SC, 0, g->z * SC);
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(31));
        box(-0.55f, 0.02f, -0.55f, -0.47f, 0.06f, 0.55f, 240, 40, 40);
        box(0.47f, 0.02f, -0.55f, 0.55f, 0.06f, 0.55f, 240, 40, 40);
        glPopMatrix(1);
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(26));
    }

    if (st_wall_t > 0) {                 /* a round hit a wall: pale spark where it stopped */
        glPushMatrix();
        glTranslatef(st_wall_x * SC, 1.30f * SC, st_wall_z * SC);
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(30));
        box(-0.06f, -0.06f, -0.06f, 0.06f, 0.06f, 0.06f, 230, 210, 160);
        glPopMatrix(1);
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(26));
    }
    if (st_fx_t > 0) {
        glPushMatrix();
        glTranslatef(st_fx_x * SC, 1.30f * SC, st_fx_z * SC);
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(31));
        box(-0.10f, -0.10f, -0.10f, 0.10f, 0.10f, 0.10f, 250, 36, 34);
        glPopMatrix(1);
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(26));
    }
}

/* ---- bottom screen (phone map + HUD icons) ------------------------------------------------------ */
void street_map_draw(u16 *fb, int d)
{
    if (d < 0 || d >= N_DIST) return;
    for (int k = 0; k < 2; k++) {                     /* corner buyers: green squares */
        int x = 128 + (int)(st_buy_x[d][k] * 2.6f), y = 96 + (int)(st_buy_z[d][k] * 1.6f);
        fill_rect(fb, x - 2, y - 2, x + 3, y + 3, RGB15(8, 26, 12));
        fill_rect(fb, x - 1, y - 1, x + 2, y + 2, RGB15(14, 31, 18));
    }
    for (int i = 0; i < N_ENEMY; i++) {
        Gang *g = &en[d][i];
        if (!g->alive) continue;
        int x = 128 + (int)(g->x * 2.6f), y = 96 + (int)(g->z * 1.6f);
        if (g->leader) {
            int m = master_of(d, i);
            int taken = (m >= 0 && (ec_masters & (1 << m)));
            fill_rect(fb, x - 2, y - 2, x + 3, y + 3, taken ? RGB15(15, 13, 10) : RGB15(31, 24, 6));
        } else fill_rect(fb, x - 1, y - 1, x + 2, y + 2, RGB15(31, 6, 6));
    }
}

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
    snprintf(b, sizeof b, "HP %d", st_hp);
    draw_text(fb, font_ui_bin, 6, 11, b, st_hp < 35 ? RGB15(31, 8, 8) : RGB15(31, 31, 31));
    fill_rect(fb, 42, 12, 94, 17, RGB15(10, 10, 14));
    int w = st_maxhp > 0 ? st_hp * 48 / st_maxhp : 0; if (w < 0) w = 0; if (w > 48) w = 48;
    if (w) fill_rect(fb, 42, 12, 42 + w, 17, st_hp < 35 ? RGB15(30, 8, 8) : (st_hp < 65 ? RGB15(30, 22, 6) : RGB15(10, 28, 14)));
    int wa = st_weapon; if (wa < 0 || wa >= N_WEAP || !(st_have_mask & (1 << wa))) wa = 0;
    if (reload_cd > 0 && reload_w == wa) snprintf(b, sizeof b, "RELOAD");
    else snprintf(b, sizeof b, "%s %d/%d", WSHORT[wa], st_clip[wa], st_ammo[wa]);
    draw_text(fb, font_ui_bin, 96, 11, b, (st_clip[wa] > 0 || reload_cd > 0) ? RGB15(31, 26, 8) : RGB15(31, 8, 8));
    snprintf(b, sizeof b, "M%d/8", econ_masters_count());
    draw_text(fb, font_ui_bin, 160, 11, b, RGB15(24, 25, 31));
    for (int i = 0; i < 5; i++) wanted_star(fb, 198 + i * 10, 11, i < ec_heat);
    /* FEAR row under the header: five bars for the district you are in */
    draw_text(fb, font_ui_bin, 6, 22, "FEAR", RGB15(31, 14, 20));
    for (int i = 0; i < 5; i++) {
        int on = i < ec_fear[d];
        fill_rect(fb, 34 + i * 11, 23, 42 + i * 11, 31, RGB15(9, 9, 13));
        if (on) fill_rect(fb, 35 + i * 11, 24, 41 + i * 11, 30, RGB15(31, 10 + i * 3, 8));
    }
    snprintf(b, sizeof b, "PLAIN %d  CURSED %d", ec_plain, ec_cursed);
    draw_text_fit(fb, font_ui_bin, 186, 22, b, RGB15(24, 25, 31), 136);
}

void street_objective_draw(u16 *fb)
{
    int d = st_district; if (d < 0 || d >= N_DIST) d = 0;
    char b[80];
    /* the eight-tape ritual: name the target and the act that comes next */
    {
        int n = econ_masters_count();
        fill_rect(fb, 4, 156, 252, 168, RGB15(3, 1, 5));
        fill_rect(fb, 4, 156, 252, 157, RGB15(29, 23, 7));
        if (st_story_step == 4) {
            draw_text_fit(fb, font_ui_bin, 128, 159, "ALL 8 TAPES. GO TO RIVERSIDE WAREHOUSE.", RGB15(31, 12, 18), 242);
        } else if (st_story_step == 1) {
            draw_text_fit(fb, font_ui_bin, 128, 159, "RECORD THE MURDER. HOLD R ON THE BODY.", RGB15(31, 20, 20), 242);
        } else if (st_story_step == 2) {
            draw_text_fit(fb, font_ui_bin, 128, 159, "PRESS THE MURDER AUDIO AT THE TAPE LAB.", RGB15(31, 26, 8), 242);
        } else if (st_story_step == 3) {
            draw_text_fit(fb, font_ui_bin, 128, 159, "SELL THE CURSED DUB. FEED THE FEAR.", RGB15(10, 28, 14), 242);
        } else {
            int m = st_story_master;
            if (m >= 0 && MASTERS[m].dist == d) snprintf(b, sizeof b, "TAPE %d/8  KILL %s", n + 1, MASTERS[m].shortn);
            else if (m >= 0) snprintf(b, sizeof b, "TAPE %d/8  GO TO %s", n + 1, DIST_NAME[MASTERS[m].dist]);
            else snprintf(b, sizeof b, "TAPE %d/8  HUNT THE PRODUCERS", n + 1);
            draw_text_fit(fb, font_ui_bin, 128, 159, b, RGB15(31, 26, 8), 242);
        }
    }
    if (st_rec_on) {
        int w = st_rec_prog * 130 / REC_FRAMES; if (w > 130) w = 130;
        fill_rect(fb, 4, 168, 252, 185, RGB15(2, 2, 5));
        fill_rect(fb, 4, 168, 252, 169, RGB15(29, 23, 7));
        fill_rect(fb, 14, 173, 14, 180, RGB15(26, 8, 8)); fill_rect(fb, 19, 173, 19, 180, RGB15(26, 8, 8));
        fill_rect(fb, 10, 175, 23, 177, RGB15(26, 8, 8));
        draw_text(fb, font_ui_bin, 30, 172, "REC", RGB15(31, 12, 12));
        fill_rect(fb, 62, 174, 196, 181, RGB15(14, 14, 18));
        if (w > 0) fill_rect(fb, 62, 174, 62 + w, 181, RGB15(190 >> 3, 24 >> 3, 24 >> 3) | BIT(15));
        draw_text_fit(fb, font_ui_bin, 224, 172, "HOLD R", RGB15(31, 26, 8), 52);
        return;
    }
    if (st_near_body >= 0) {
        draw_text_fit(fb, font_ui_bin, 128, 171, "HOLD R: RECORD THE SAMPLE", RGB15(31, 26, 8), 246);
        return;
    }
    if (st_near_buyer >= 0) {
        int price = ec_cursed > 0 ? econ_price(d, 1, ec_cstack[ec_cursed - 1]) : (ec_plain > 0 ? econ_price(d, 0, 0) : 0);
        if (price > 0) {
            snprintf(b, sizeof b, "A: SELL %s DUB  $%d", ec_cursed > 0 ? "CURSED" : "PLAIN", price);
            draw_text_fit(fb, font_ui_bin, 128, 171, b, RGB15(31, 28, 12), 246);
        } else draw_text_fit(fb, font_ui_bin, 128, 171, "NO DUBS - PRESS THEM AT THE TAPE LAB", RGB15(31, 14, 20), 246);
        return;
    }
    if (ec_sample_val > 0)
        snprintf(b, sizeof b, "SAMPLE x%d ON DECK  -  PRESS AT THE TAPE LAB", ec_sample_val);
    else
        snprintf(b, sizeof b, "MASTERS %d/8   FEAR %d   DUB %d", econ_masters_count(), ec_fear[d], ec_plain + ec_cursed);
    draw_text_fit(fb, font_ui_bin, 128, 171, b, RGB15(24, 25, 31), 246);
}
