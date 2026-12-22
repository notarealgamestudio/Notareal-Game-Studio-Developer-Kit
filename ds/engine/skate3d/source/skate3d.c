// NOTAREAL Game Studio - DS 3D skating engine (third person park, real 3D skater, solved feet, motion layer).
// Built from the Jabroni Hawk engine in ICW and generalised: the park, skater, goals and physics come from the game data block (SKCF section).
#include "icw.h"
#include "../../../shared/skate_tricks.h"
#include "motion.h"
#include "aset.h"
#include "../../common/nrfeel.h"
static Feel FEEL;   /* shared game feel: the bail shakes the camera (WP-7.2) */
typedef struct { char id[4]; unsigned off, size; } NrgSection;
typedef struct { char magic[8]; unsigned capacity, used, count; NrgSection sec[]; } NrgHeader;
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef __NDS__
#include <fat.h>
#include <nds/card.h>        /* the cart's backup chip: EEPROM or FLASH, no FAT and no ARM7 help needed */
#include <nds/arm9/dldi.h>   /* dldiSetMode: run the SD driver on the ARM9, never on our own ARM7 */
#endif
#include "font_ui_bin.h"
#include "font_big_bin.h"
#include "skate_faces.h"

extern const unsigned char nr_gamedata[];
static u16 *fb;
#define DEG 57.2958f
typedef struct { float x0, z0, x1, z1, h; int kind; } Rail;       // kind 0 rail, 1 ledge, 2 coping
typedef struct { float x, z, hw, hd, h; int kind; } Ramp;           // kind 0 spine / kicker, 1 funbox
typedef struct { float x0, z0, x1, z1, h; } Obst;                    // solid block to jump over (dumpster, stairs gap)
typedef struct { int type, val; const char *text; } Goal;           // 0 score, 1 letters, 2 obstacle, 3 combo size, 4 grind frames, 5 manual frames, 6 spins (half turns)
typedef struct { const char *name; u8 sky0[3], sky1[3], slab[3], walls[3], deck[3]; float qh; int nrail; Rail rail[8]; int nramp; Ramp ramp[4]; int nobs; Obst obs[2]; float let[7][3]; float sx, sz, yaw; Goal goal[3]; float ax, az; } Park;
static const Park PARKS[3] = {
    { "PLAZA", { 150, 196, 240 }, { 60, 110, 210 }, { 150, 150, 154 }, { 150, 150, 160 }, { 110, 90, 60 }, 2.2f,
      5, { { -12, -6, -2, -6, 0.7f, 0 }, { 4, 6, 14, 6, 0.7f, 0 }, { -15, 2, -15, 10, 0.9f, 0 }, { -7, 7.85f, -5, 7.85f, 0.5f, 1 }, { 5, 7.85f, 7, 7.85f, 0.5f, 1 } },
      1, { { 0, 0, 2.0f, 1.4f, 0.7f, 0 } }, 1, { { 7, -5.6f, 9, -4.4f, 1.2f } },
      { { -7, 1.6f, -6 }, { 0, 2.6f, 0 }, { 9, 1.6f, 6 }, { -15, 2.0f, 6 }, { 8, 2.4f, -5 }, { 0, 4.5f, 13 }, { 0, 4.5f, -13 } }, 3.5f, 3, 180,
      { { 0, 10000, "SCORE 10,000" }, { 2, 0, "KICKFLIP OVER THE DUMPSTER" }, { 1, 0, "COLLECT ALL 7 LETTERS" } } },
    { "BOWL", { 250, 170, 120 }, { 90, 70, 150 }, { 176, 166, 150 }, { 190, 150, 120 }, { 90, 80, 70 }, 3.2f,
      6, { { -10, -5, -2, -5, 0.8f, 0 }, { 3, 5, 11, 5, 0.8f, 0 }, { 14, -4, 14, 4, 1.0f, 0 }, { -14, -4, -14, 4, 1.0f, 0 }, { -4, -9, 4, -9, 0.55f, 1 }, { -4, 9, 4, 9, 0.55f, 1 } },   /* manual pads in front of each vert wall, a rail down each side wall: a flow line wall to wall */
      3, { { 0, 0, 3.0f, 2.6f, 1.0f, 1 }, { -9, 5, 2.0f, 1.4f, 0.7f, 0 }, { 9, -5, 2.0f, 1.4f, 0.7f, 0 } }, 1, { { -8, -9.4f, -6, -8.2f, 1.0f } },
      { { -9, 1.6f, 5 }, { 0, 2.2f, 0 }, { 9, 1.6f, -5 }, { -14, 2.4f, 0 }, { 14, 2.4f, 0 }, { 0, 5.0f, 13 }, { 0, 5.0f, -13 } }, -3.5f, 8, 180,
      { { 0, 15000, "SCORE 15,000" }, { 3, 6, "COMBO OF 6 TRICKS" }, { 6, 4, "LAND A 720 SPIN" } } },
    { "STREET", { 170, 180, 200 }, { 80, 96, 140 }, { 128, 128, 132 }, { 120, 112, 108 }, { 70, 70, 76 }, 0.0f,
      6, { { -14, -8, -4, -8, 0.7f, 0 }, { 2, -8, 12, -8, 0.5f, 1 }, { -12, 6, -2, 6, 0.9f, 0 }, { 4, 6, 14, 6, 0.5f, 1 }, { 15, -4, 15, 6, 0.7f, 0 }, { -6, 0, 6, 0, 0.5f, 1 } },
      2, { { 0, 10, 3.0f, 2.0f, 0.9f, 1 }, { -8, -2, 2.0f, 1.4f, 0.7f, 0 } }, 2, { { -3, -12.4f, 3, -11.2f, 1.5f }, { 8, 1.8f, 10, 3.2f, 1.1f } },
      { { -12, 1.6f, -8 }, { -9, 1.6f, 6 }, { 0, 2.0f, 0 }, { 14, 1.6f, -6 }, { 0, 2.6f, 10 }, { -14, 1.8f, 12 }, { 10, 2.6f, -2 } }, 0, -4, 0,
      { { 0, 12000, "SCORE 12,000" }, { 4, 140, "GRIND 2+ SECONDS" }, { 5, 180, "MANUAL 3 SECONDS" } } } };
static const Park *PK = &PARKS[0];
static float AX = 18.2f, AZ = 16.2f, KX = 1.0f, KZ = 1.0f;   /* arena half extents (m) and how many times bigger than the old 36 x 32 m slab it is */
static float lastrise;                                        /* rise per frame of the ground under the skater last frame (ramp launch) */
// ---- custom park from the shared level builder ('SKPK' section, written by kit/nrkit.js buildDSSkate): rails, ramps, obstacles, letters, colours, spawn
static Park CUSTOM; static int have_custom;
/* one 224-byte park blob, shared by SKPK (one park) and each record of SKLV (the campaign) */
static void park_from_blob(Park *dst, const unsigned char *p, int base)
{
    if (!p[0]) return;
    #define S16(o) ((short)(p[o] | (p[(o) + 1] << 8)))
    *dst = PARKS[base]; dst->name = "YOUR PARK"; dst->qh = (signed char)p[1] / 10.0f;
    int nr = p[2] > 8 ? 8 : p[2], nm = p[3] > 4 ? 4 : p[3], no = p[4] > 2 ? 2 : p[4];
    for (int k = 0; k < 3; k++) { dst->sky0[k] = p[5 + k]; dst->sky1[k] = p[8 + k]; dst->slab[k] = p[11 + k]; dst->walls[k] = p[14 + k]; dst->deck[k] = p[17 + k]; }
    dst->sx = (signed char)p[20] / 2.0f; dst->sz = (signed char)p[21] / 2.0f; dst->yaw = (float)(p[22] | (p[23] << 8));
    dst->nrail = nr; for (int k = 0; k < nr; k++) { int o = 24 + k * 12; dst->rail[k] = (Rail){ S16(o) / 10.0f, S16(o + 2) / 10.0f, S16(o + 4) / 10.0f, S16(o + 6) / 10.0f, p[o + 8] / 10.0f, p[o + 9] }; }
    dst->nramp = nm; for (int k = 0; k < nm; k++) { int o = 120 + k * 10; dst->ramp[k] = (Ramp){ S16(o) / 10.0f, S16(o + 2) / 10.0f, p[o + 4] / 10.0f, p[o + 5] / 10.0f, p[o + 6] / 10.0f, p[o + 7] }; }
    dst->nobs = no; for (int k = 0; k < no; k++) { int o = 160 + k * 10; dst->obs[k] = (Obst){ S16(o) / 10.0f, S16(o + 2) / 10.0f, S16(o + 4) / 10.0f, S16(o + 6) / 10.0f, p[o + 8] / 10.0f }; }
    for (int k = 0; k < 7; k++) { int o = 180 + k * 6; dst->let[k][0] = S16(o) / 10.0f; dst->let[k][1] = S16(o + 2) / 10.0f; dst->let[k][2] = S16(o + 4) / 10.0f; }
    dst->ax = p[222] * 0.5f; dst->az = p[223] * 0.5f;      /* arena half extents, m x2; 0 keeps the old slab */
    #undef S16
}
static void load_custom_park(int base)
{
    const NrgHeader *H = (const NrgHeader *)nr_gamedata; have_custom = 0; if (!H->used) return;
    for (unsigned i = 0; i < H->count; i++) if (!memcmp(H->sec[i].id, "SKPK", 4)) {
        const unsigned char *p = nr_gamedata + H->sec[i].off; if (H->sec[i].size < 222 || !p[0]) return;
        park_from_blob(&CUSTOM, p, base); have_custom = 1;
    }
}
/* the four-level campaign: SKLV holds a 4-byte header and up to four 336-byte records. A record is
 * title[24], seconds u16, score goal u16, the same 224-byte park blob as SKPK, then three goals:
 * type u8 at 252, value u16 at 255, text[24] at 261. */
#define LV_REC 336
static unsigned char CAMP[9][LV_REC]; static int CAMP_N, CAMP_I;
static int camp_u16(const unsigned char *p, int o) { return p[o] | (p[o + 1] << 8); }
static void load_campaign(void)
{
    const NrgHeader *H = (const NrgHeader *)nr_gamedata; CAMP_N = CAMP_I = 0; if (!H->used) return;
    for (unsigned i = 0; i < H->count; i++) if (!memcmp(H->sec[i].id, "SKLV", 4)) {
        const unsigned char *p = nr_gamedata + H->sec[i].off; unsigned n = H->sec[i].size; if (n < 4) return;
        int c = p[0] > 9 ? 9 : p[0]; if ((unsigned)(4 + c * LV_REC) > n) return;
        for (int k = 0; k < c; k++) memcpy(CAMP[k], p + 4 + k * LV_REC, LV_REC);
        CAMP_N = c; return;
    }
}
static Rail rl[16]; static int nrl;
#define RAILS rl
#define NRAIL nrl
#define LET (PK->let)
static const u32 *dl_park;
static int lm_which;
// game config (SKCF section); defaults give the plaza with the stock skater
/* cap, pop and grav come from Tony Hawk's Proving Ground on the DS, read out of its skater object in a real run (see
 * docs/THPS_REFERENCE.md and docs/research/sk8land/README.md for the addresses and the frame-by-frame table).
 *   cap  = 0.152 units a frame, the steady speed while the run key is held;
 *   grav = 0.0058 units a frame per frame, the step the vertical speed lost on every frame of a jump;
 *   pop  = 0.087, chosen so that a full-speed ollie leaves at 0.101 units a frame, the value measured in the air.
 * Before this the same three were 0.17, 0.171 and 0.011, so an ollie climbed about 1.5 m against Proving Ground's 0.9 m
 * and the ramps threw the board much higher again. */
static struct { int park, seconds, goal; float cap, pop, grav; int sex, skin, hair, hairc, eyes, beard, top, pants, boots; float height, build; u16 deck; float push_pow, push_rate, spin_speed, air_ctl, trick_speed, land_win, balance, turn_rate, tuck, pump, spin_vert, spin_build, spin_max, land_base, land_air, lip_launch, hang, bail_frames; char title[32]; } CF = { 0, 120, 0, 0.152f, 0.087f, 0.0058f, 0, 2, 0, 1, 1, 0, 1, 2, 4, 1.0f, 1.0f, 0, 1.0f, 14.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.76f, 1.15f, 0.0140f, 6.0f, 0.50f, 20.0f, 70.0f, 6.0f, 0.80f, 0.0003f, 75.0f, "SKATE SESSION" };
static void select_level(int i)
{
    const unsigned char *p = CAMP[i];
    memcpy(CF.title, p, 24); CF.title[24] = 0; if (!CF.title[0]) strcpy(CF.title, "GLORIFIED CREW");
    CF.seconds = camp_u16(p, 24); if (!CF.seconds) CF.seconds = 120;
    CF.goal = camp_u16(p, 26);
    park_from_blob(&CUSTOM, p + 28, CF.park); CUSTOM.name = (const char *)p;
    for (int k = 0; k < 3; k++) { CUSTOM.goal[k].type = p[252 + k]; CUSTOM.goal[k].val = camp_u16(p, 255 + 2 * k); CUSTOM.goal[k].text = (const char *)(p + 261 + 24 * k); }
    for (int k = 0; k < 7; k++) if (i < 4 && CUSTOM.let[k][1] > 2.6f) CUSTOM.let[k][1] = 2.6f;      /* letters too high to ollie to were impossible to collect (the mall's balcony letters are the exception: they are on the upper floor) */
    have_custom = 1;
}
// bottom-screen combo coach (SKCH section): seven move cards. The defaults mirror kit/nrkit.js SKATE_COACH.
typedef struct { char name[16], combo[16], hint[16]; } Coach;
static Coach COACH[7] = {                                     /* the owner's pad: B ollie, DIR + Y flip, DIR + A grab, DIR + X grind, UP/DOWN manual, LEFT/RIGHT spin */
    { "OLLIE", "HOLD, RELEASE", "HOLD B, RELEASE" },
    { "KICKFLIP", "IN AIR", "LEFT + Y IN AIR" },
    { "GRAB", "IN AIR", "DIR + A IN AIR" },
    { "GRIND", "NEAR RAIL", "DIR + X AT RAIL" },
    { "MANUAL", "ON GROUND", "TAP UP THEN DOWN" },
    { "SPIN", "IN AIR", "LEFT / RIGHT IN AIR" },
    { "SPECIAL", "METER FULL", "FULL BAR + KEY" }
};
static const char *COACH_GLYPH[7] = { "B", "Y", "A", "X", "D-PAD", "D-PAD", "GOLD" };
static void load_coach(void)
{
    const NrgHeader *H = (const NrgHeader *)nr_gamedata; if (!H->used) return;
    for (unsigned i = 0; i < H->count; i++) if (!memcmp(H->sec[i].id, "SKCH", 4)) {
        const unsigned char *p = nr_gamedata + H->sec[i].off; unsigned n = H->sec[i].size; if (n < 4) return;
        int count = p[0] > 7 ? 7 : p[0];
        for (int k = 0; k < count; k++) { int o = 4 + k * 48; if ((unsigned)(o + 48) > n) break; memcpy(COACH[k].name, p + o, 15); COACH[k].name[15] = 0; memcpy(COACH[k].combo, p + o + 16, 15); COACH[k].combo[15] = 0; memcpy(COACH[k].hint, p + o + 32, 15); COACH[k].hint[15] = 0; }
    }
}
static void load_cfg(void)
{
    const NrgHeader *H = (const NrgHeader *)nr_gamedata; if (!H->used) return;
    for (unsigned i = 0; i < H->count; i++) if (!memcmp(H->sec[i].id, "SKCF", 4)) {
        const unsigned char *p = nr_gamedata + H->sec[i].off; unsigned n = H->sec[i].size; if (n < 80) return;
        #define U(k) (p[(k) * 2] | (p[(k) * 2 + 1] << 8))
        CF.park = U(0) % 3; CF.seconds = U(1) ? U(1) : 120; CF.goal = U(2); if (U(3)) CF.cap = U(3) / 100.0f; if (U(4)) CF.pop = U(4) / 100.0f; if (U(5)) CF.grav = U(5) / 1000.0f;
        CF.sex = U(6) & 1; CF.skin = U(7) & 7; CF.hair = U(8) & 7; CF.hairc = U(9) & 7; CF.eyes = U(10) & 3; CF.beard = U(11) & 3; CF.top = U(12) % 10; CF.pants = U(13) % 10; CF.boots = U(14) % 10;
        CF.height = U(15) ? U(15) / 100.0f : 1.0f; CF.build = U(16) ? U(16) / 100.0f : 1.0f; CF.deck = U(17);
        memcpy(CF.title, p + 40, 32); CF.title[31] = 0; if (!CF.title[0]) strcpy(CF.title, "SKATE SESSION");
        if (n >= 120) {   /* movement fields (WP-7.160): old ROMs and parks with zeros keep the defaults */
            if (U(18)) CF.push_pow = U(18) / 100.0f; if (U(19)) CF.push_rate = U(19);
            if (U(36)) CF.spin_speed = U(36) / 100.0f; if (U(37)) CF.air_ctl = U(37) / 100.0f; if (U(38)) CF.trick_speed = U(38) / 100.0f;
            if (U(39)) CF.land_win = U(39) / 100.0f; if (U(40)) CF.balance = U(40) / 100.0f;
            if (U(41)) CF.turn_rate = U(41) / 100.0f; if (U(42)) CF.tuck = U(42) / 100.0f; if (U(43)) CF.pump = U(43) / 10000.0f;
            if (U(44)) CF.spin_vert = U(44) / 100.0f; if (U(45)) CF.spin_build = U(45) / 100.0f; if (U(46)) CF.spin_max = U(46) / 100.0f;
            if (U(47)) CF.land_base = U(47) / 10.0f; if (U(48)) CF.land_air = U(48) / 10.0f; if (U(49)) CF.lip_launch = U(49) / 100.0f;
            if (U(50)) CF.hang = U(50) / 10000.0f; if (U(51)) CF.bail_frames = U(51);
        }
        #undef U
    }
}


// world state
static float sx, sz, sy, vy, yaw, yawvis, spd, camyaw, spin, pitch_s, roll_s;
static float spin_acc;      /* the spin rate of this air, degrees a frame: it builds while LEFT or RIGHT is held */
static char air_last[64];   /* the last flip or grab of this air, so the spin is named with it (540 KICKFLIP) */
static int wr_t, wr_side, hp_done; static float wr_yaw;          // wall ride timer / side / heading, handplant done
/* WP-7.163: the wall ride also runs on solid walls (mall shop blocks, food court walls, dumpsters). wr_box marks a
 * ride on a solid face (its solid_at id is wr_hit), held WALL_GAP in front of the face; wr_nx, wr_nz, wr_c are
 * that face: normal pointing into the park and plane n.pos = wr_c. Boundary walls (the arena sides and the far end
 * wall) are ridden on their own line, wr_box = 0. */
#define WALL_GAP 0.36f
#define WALL_REACH 0.85f
static int wr_box, wr_hit; static float wr_nx, wr_nz, wr_c, wr_tx, wr_tz;
static float vz_air;                                  // sideways drift of a vert air: out over the coping, then pulled back into the ramp
static int vturn_done, rev_t, bank_t, stall_t, still_t; static float vhold;   /* still_t: no coping grab for a moment after a drop-in */
static int crouch_t, sw, air_lv, lv_t, q180_t, q180_dir, qtap_dir, qtap_t, xfer_spine, xfer_hip, xfer_done;   /* WP-7.160 movement state */
static float air_att, cam_spd; static int bail_tot = 75, bail_getup = 15;
static int g_last = -1, g_left;   /* the rail just left, and how long it stays off-limits: a held X must not re-lock in the same spot */
volatile int g_polys, g_verts; volatile u32 g_mark[24];   /* display-list size at stages of build_park (test probe) */
/* the Tony Hawk DS button layout (American Sk8land): B hold crouch / release ollie, Y flip, A grab, X grind, R revert */
#define K_OLLIE KEY_B
#define K_FLIP  KEY_Y
#define K_GRAB  KEY_A
#define K_GRIND KEY_X
static int land_win, sp_drain, man_tap, man_tap_t;   /* man_tap: last of UP/DOWN tapped on the ground (1 up, -1 down), for the UP-DOWN manual */ static unsigned rep_h[24]; static int rep_n[24], rep_c;   /* THPS: plain-landing window, idle special drain, repeated tricks in a combo */
static int air, vert, crouch, grab, grind = -1, gtype, gdir, bail_t, special_on, manual, over_dump, msg_t;
/* The four landing clips, as the DS reference has them: LAND, HIGH_LANDING, LANDMANUAL, CROUCHEDLAND. The clip is
 * picked by what happened (see land()), plays for land_dur frames and fades out; was_manual remembers that the air
 * began with a manual, so that landing plays the manual clip. */
static int land_t, land_kind, land_dur, was_manual;
enum { LAND_PLAIN, LAND_HIGH, LAND_MANUAL, LAND_CROUCH };
static float gbal, gvel, lbal, lvel, gpos, mbal, mvel, grind_mult;   /* three balance meters: rail (g), lip (l) and manual (m) */
static int ln_air;      /* inside a line: the skater left a grind, manual or revert, so the next ollie must not bank the combo */
// board animation: target / current rotation about x (impossible), y (shove-it), z (flip)
static float bt[3], bc[3], board_lift, board_pitch_extra, push_t;
static float bx_w, by_w, bz_w, bvx, bvy, bvz, bspin;                  // the board on its own after a bail
static int score, combo_pts, combo_n, special, timer, letters, did_dumpster, trick_n, flip_comp[3], grab_t, air_t;
static int flip_n, flip_t, man_btn, man_btn_t, up2_t, seq_a, seq_b, seq_t, gtap_t;   /* the pads chains: Y tap flips, flatland taps, special sequences, grind taps */
static int mflat_t, mflat_kind, bflip_t, bflip_dir, bflip_n, touch_cd, hold_t, endless_t, bk_tap_t, natas_done;   /* table tricks: flatland, body flips, touch specials, timers */
static int grab_n;   /* the air frame of the first grab, for the A-twice rows */
/* The trick the legs are playing while airborne, and the body roll that follows it. Before this the air pose was one
 * tuck for every trick, so a kickflip, a heelflip and a shove-it all looked like the skater standing still while the
 * board spun under him: the owner "can't tell what move the skater is doing". The number is the pad direction map used
 * by the flip code: 1 impossible, 2 pop shove-it, 3 kickflip, 4 heelflip, 5 hardflip, 6 inward heelflip, 7 varial
 * kickflip, 8 varial heelflip. 0 means no trick for the legs to play. */
static int flip_kind; static float air_roll;
/* the eight directions the pad gives a trick, as one number: 0 none, 1 up, 2 down, 3 left, 4 right, 5 up-left, 6 up-right, 7 down-left, 8 down-right */
static int dirn(int dx, int dy) { if (dy > 0) return dx < 0 ? 5 : dx > 0 ? 6 : 1; if (dy < 0) return dx < 0 ? 7 : dx > 0 ? 8 : 2; return dx < 0 ? 3 : dx > 0 ? 4 : 0; }
static char combo_str[64], msg[40];
static char call_name[64]; static int call_pts, call_t, call_bank;   /* THPS-style live move callout on the top screen */
/* Tony Hawk prints the spin side and size in front of the move: LEFT in the air is frontside (FS 360),
 * RIGHT is backside (BS 360), as measured on Proving Ground. */
static const char *spin_side(float s) { return s < 0 ? "FS" : "BS"; }
static void spin_name(char *b, int n, int half, const char *base, float sp)
{
    if (base && base[0]) snprintf(b, n, "%s %d %s", spin_side(sp), half * 180, base);
    else snprintf(b, n, "%s %d", spin_side(sp), half * 180);
}
static const Look *skater;
static int skater_sel, look_dirty, ending_on, lv_full, ending_seen, gb_full, ivy_t;   /* 0 Tony, 1 Junior, 2 Paulie, 3 Chris, 4 Vito, 5 Adriana, 6 Feech */
static u32 sk_done;            /* 20 bits: skater 1..4 (index (sk-1)*5 + level 0..4) played to the results screen */
/* ---- career save + stat upgrades (the "fuller game" layer) -------------------------------------------------
 * SV holds best score per level, which goals were ever finished, clean levels, the story ending flag, the chosen
 * skater and eight stat levels (0..5). A stat point is earned per goal finished for the first time and per clean
 * level (all letters + all gabagool); points are never stored, they are earned minus spent, so a corrupt count cannot
 * hand out free upgrades. Three independent slots live on the cart's backup chip (EEPROM or FLASH: the save chip every
 * DS cart and every emulator that emulates a DS cart has), or in one .sav file through FAT when no chip answers.
 * Each slot is one 64-byte block with its own magic and checksum; a 64-byte settings block remembers the active slot.
 * On the chip the settings live at 0 and the slots at 1024+ (type 2/3) or 64+ (512-byte type 1). A 41-byte single-slot
 * save from an older build is moved into slot 1. With no chip and no card the same records live in RAM for the run, so
 * the slot menu still works. Why not FAT alone: this held the save back before (ds/docs/TONY_SOPRANO_SKATER_FIXES.md).
 * FAT needs a DLDI card driver, the kit's own ARM7 (ds/arm7) carries no such driver, and DraStic does not patch one in
 * (its readme: "no automatic DLDI patching"), so FAT is the fallback and never the first choice. */
#define SV_LV 9
#define SV_BLK 64                       /* one whole block: the smallest unit an EEPROM reads or writes */
#define SV_SLOTS 3
#define SV_OFF 0                        /* byte offset of the settings block in the backup chip */
#define SV_SET_MAGIC 0x31535354u        /* "TSS1" */
/* v3 record (WP-7.160), 62 bytes inside the 64-byte block: nine levels (hi, goals), NINE stats packed 3 bits each
 * (27 bits in 4 bytes), nine clean and nine gabagool bits, the chosen skater (0..6) + ending flag, and 20 bits of
 * "skated this level to the results with this unlockable skater" (4 skaters x 5 levels). Older saves migrate: V2
 * 61 bytes (eight stats), V1 41 bytes and the oldest 37 bytes. */
#define SV_MAGIC_V2 0x53505354u
typedef struct __attribute__((packed)) { u32 magic; u32 hi[SV_LV]; u8 goals[SV_LV], stb[4], clean[2], gab[2], flags, skdone[3], crc; } SvRec;
typedef struct __attribute__((packed)) { u32 magic; u32 hi[SV_LV]; u8 goals[SV_LV], stb[3], clean[2], gab[2], flags, skdone[3], crc; } SvV2;
typedef struct __attribute__((packed)) { u32 magic; u32 hi[5]; u8 goals[5], st[8], full, ending, skater, crc; } SvV1;
typedef struct __attribute__((packed)) { u32 magic; u32 hi[5]; u8 goals[5], st[4], full, ending, skater, crc; } SvOld;
static SvRec SV;
static u8 SVST[9];
typedef char svrec_fits_block[sizeof(SvRec) <= SV_BLK ? 1 : -1];
static u8 sv_ram_set[SV_BLK] __attribute__((aligned(4)));
static u8 sv_ram[SV_SLOTS][SV_BLK] __attribute__((aligned(4)));
static int sv_ram_ok[SV_SLOTS];
static int activeSlot, menuSlot;
typedef struct { int valid, pct, goals, clean, gab, ending, skater; } SvSlotInfo;
static SvSlotInfo slotInfo[SV_SLOTS];
static char sv_path[256];
static int sv_ok, sv_type, sv_media, free_mode;   /* sv_media 1 = cart chip, 2 = FAT file; sv_type 1/2/3 = EEPROM/EEPROM/FLASH */
static const u8 sv_zero[SV_BLK];
static u8 sv_crc_of(const SvRec *r) { const u8 *p = (const u8 *)r; u8 c = 7; for (unsigned i = 4; i < sizeof(SvRec) - 1; i++) c = (u8)(c * 31 + p[i]); return c; }
static u8 sv_v2_crc_of(const SvV2 *r) { const u8 *p = (const u8 *)r; u8 c = 7; for (unsigned i = 4; i < sizeof(SvV2) - 1; i++) c = (u8)(c * 31 + p[i]); return c; }
static u8 sv_v1_crc_of(const SvV1 *r) { const u8 *p = (const u8 *)r; u8 c = 7; for (unsigned i = 4; i < sizeof(SvV1) - 1; i++) c = (u8)(c * 31 + p[i]); return c; }
static u8 sv_old_crc_of(const SvOld *r) { const u8 *p = (const u8 *)r; u8 c = 7; for (unsigned i = 4; i < sizeof(SvOld) - 1; i++) c = (u8)(c * 31 + p[i]); return c; }
static u8 sv_crc(void) { return sv_crc_of(&SV); }
static void sv_st_pack(void) { u32 v = 0; for (int i = 0; i < 9; i++) v |= (u32)(SVST[i] & 7) << (i * 3); SV.stb[0] = v & 255; SV.stb[1] = (v >> 8) & 255; SV.stb[2] = (v >> 16) & 255; SV.stb[3] = (v >> 24) & 255; }
static void sv_st_unpack(const u8 *b) { u32 v = b[0] | ((u32)b[1] << 8) | ((u32)b[2] << 16) | ((u32)b[3] << 24); for (int i = 0; i < 9; i++) { SVST[i] = (v >> (i * 3)) & 7; if (SVST[i] > 5) SVST[i] = 5; } }
static int sv_from_v2(const u8 *b)   /* 61-byte eight-stat record -> nine stats (SWITCH at 0) */
{
    SvV2 o; memcpy(&o, b, sizeof o);
    if (o.magic != SV_MAGIC_V2 || o.crc != sv_v2_crc_of(&o)) return 0;
    memset(&SV, 0, sizeof SV); memset(SVST, 0, sizeof SVST); SV.magic = SV_MAGIC_V2 + 1;
    memcpy(SV.hi, o.hi, sizeof SV.hi); memcpy(SV.goals, o.goals, sizeof SV.goals);
    u32 v = o.stb[0] | ((u32)o.stb[1] << 8) | ((u32)o.stb[2] << 16);
    for (int i = 0; i < 8; i++) SVST[i] = (v >> (i * 3)) & 7; sv_st_pack();
    memcpy(SV.clean, o.clean, 2); memcpy(SV.gab, o.gab, 2); memcpy(SV.skdone, o.skdone, 3); SV.flags = o.flags;
    SV.crc = sv_crc();
    return 1;
}
static int sv_from_v1(const u8 *b)
{
    SvV1 o; memcpy(&o, b, sizeof o);
    if (o.magic != SV_MAGIC_V2 || o.crc != sv_v1_crc_of(&o)) return 0;
    memset(&SV, 0, sizeof SV); memset(SVST, 0, sizeof SVST); SV.magic = SV_MAGIC_V2 + 1;
    for (int i = 0; i < 5; i++) { SV.hi[i] = o.hi[i]; SV.goals[i] = o.goals[i]; }
    for (int i = 0; i < 8; i++) SVST[i] = o.st[i];
    SV.clean[0] = o.full & 15; SV.gab[0] = (o.full >> 4) & 15;
    SV.flags = (u8)((o.skater <= 4 ? o.skater : 0) | (o.ending ? 8 : 0));
    sv_st_pack(); SV.crc = sv_crc();
    return 1;
}
static int sv_from_old(const u8 *b)
{
    SvOld o; memcpy(&o, b, sizeof o);
    if (o.magic != SV_MAGIC_V2 || o.crc != sv_old_crc_of(&o)) return 0;
    memset(&SV, 0, sizeof SV); memset(SVST, 0, sizeof SVST); SV.magic = SV_MAGIC_V2 + 1;
    for (int i = 0; i < 5; i++) { SV.hi[i] = o.hi[i]; SV.goals[i] = o.goals[i]; }
    for (int i = 0; i < 4; i++) SVST[i] = o.st[i];
    SV.clean[0] = o.full & 15; SV.gab[0] = (o.full >> 4) & 15;
    SV.flags = (u8)((o.skater <= 4 ? o.skater : 0) | (o.ending ? 8 : 0));
    sv_st_pack(); SV.crc = sv_crc();
    return 1;
}
static int sv_bits(int m) { int n = 0; for (; m; m >>= 1) n += m & 1; return n; }
static int sv_clean_bits(void) { return (SV.clean[0] | (SV.clean[1] << 8)) & 511; }
static int sv_gab_bits(void) { return (SV.gab[0] | (SV.gab[1] << 8)) & 511; }
static int sv_earned(void) { int n = 0, cb = sv_clean_bits(); for (int i = 0; i < SV_LV; i++) n += sv_bits(SV.goals[i] & 7) + ((cb >> i) & 1); return n; }
static int sv_spent(void) { int n = 0; for (int i = 0; i < 9; i++) n += SVST[i]; return n; }
static int sv_pts(void) { int p = sv_earned() - sv_spent(); return p < 0 ? 0 : p; }
static void sv_put32(u8 *p, u32 v) { p[0] = v & 255; p[1] = (v >> 8) & 255; p[2] = (v >> 16) & 255; p[3] = (v >> 24) & 255; }
static u32 sv_get32(const u8 *p) { return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24); }
static u32 sv_set_crc(const u8 *b) { u32 c = 2166136261u; for (int i = 4; i < 8; i++) { c ^= b[i]; c *= 16777619u; } return c; }
static void sv_set_pack(u8 *b) { memset(b, 0, SV_BLK); sv_put32(b, SV_SET_MAGIC); b[4] = (u8)(activeSlot & 3); sv_put32(b + 8, sv_set_crc(b)); }
static int sv_set_unpack(const u8 *b) { if (sv_get32(b) != SV_SET_MAGIC || sv_get32(b + 8) != sv_set_crc(b)) return 0; int a = b[4]; activeSlot = (a >= 0 && a < SV_SLOTS) ? a : 0; return 1; }
static int sv_rec_ok(const u8 *b) { SvRec t; memcpy(&t, b, sizeof t); return t.magic == SV_MAGIC_V2 + 1 && t.crc == sv_crc_of(&t); }
#ifdef __NDS__
static u32 sv_slot_addr(int i) { return sv_type == 1 ? (u32)(SV_BLK + i * SV_BLK) : (sv_type == 3 ? (u32)(1024 + i * 256) : (u32)(1024 + i * 128)); }
static void sv_chip_read(int t, u32 addr, u8 *buf, u32 len)
{
    u32 unit = t == 2 ? 128 : (t == 3 ? 256 : 8), n = ((len + unit - 1) / unit) * unit;
    static u8 tmp[256]; if (n > sizeof tmp) n = sizeof tmp;
    memset(tmp, 0, sizeof tmp);
    for (u32 a = 0; a < n; a += unit) cardReadEeprom(addr + a, tmp + a, unit, t);
    memcpy(buf, tmp, len);
}
static int sv_chip_write(int t, u32 addr, const u8 *buf, u32 len)
{
    u32 unit = t == 2 ? 128 : (t == 3 ? 256 : 8), n = ((len + unit - 1) / unit) * unit;
    static u8 tmp[256], back[256]; if (n > sizeof tmp) return 0;
    memset(tmp, 0, sizeof tmp); memcpy(tmp, buf, len);
    for (u32 a = 0; a < n; a += unit) cardWriteEeprom(addr + a, tmp + a, unit, t);
    for (int i = 0; i < 3; i++) swiWaitForVBlank();
    memset(back, 0, sizeof back);
    for (u32 a = 0; a < n; a += unit) cardReadEeprom(addr + a, back + a, unit, t);
    return memcmp(back, tmp, n) == 0;
}
#endif
static void sv_summary(int i)
{
    SvSlotInfo *si = &slotInfo[i]; memset(si, 0, sizeof *si);
    if (!sv_ram_ok[i] || !sv_rec_ok(sv_ram[i])) { sv_ram_ok[i] = 0; return; }
    SvRec s; memcpy(&s, sv_ram[i], sizeof s);
    int goals = 0; for (int k = 0; k < SV_LV; k++) goals += sv_bits(s.goals[k] & 7);
    int cb = (s.clean[0] | (s.clean[1] << 8)) & 511, gb = (s.gab[0] | (s.gab[1] << 8)) & 511;
    int clean = sv_bits(cb), gab = sv_bits(gb);
    si->valid = 1; si->goals = goals; si->clean = clean; si->gab = gab; si->ending = (s.flags >> 3) & 1; si->skater = (s.flags & 7) > 6 ? 0 : (s.flags & 7);
    int total = SV_LV * 3 + SV_LV * 2, got = goals + clean + gab; si->pct = total ? got * 100 / total : 0;
}
static void sv_persist(void)
{
    sv_set_pack(sv_ram_set);
    int ok = 0;
#ifdef __NDS__
    if (sv_media & 1) {                                          /* cart chip */
        if (sv_type == 3) { cardEepromSectorErase(SV_OFF); for (int i = 0; i < 3; i++) swiWaitForVBlank(); }
        int w = sv_chip_write(sv_type, SV_OFF, sv_ram_set, SV_BLK);
        if (w) for (int i = 0; i < SV_SLOTS; i++)
            if (!sv_chip_write(sv_type, sv_slot_addr(i), sv_ram_ok[i] ? sv_ram[i] : sv_zero, SV_BLK)) w = 0;
        if (w) ok = 1; else sv_media &= ~1;                      /* a chip that does not read back is dropped */
    }
    if ((sv_media & 2) && sv_path[0]) {
        static u8 blob[SV_BLK * (SV_SLOTS + 1)];
        memcpy(blob, sv_ram_set, SV_BLK);
        for (int i = 0; i < SV_SLOTS; i++) memcpy(blob + SV_BLK * (i + 1), sv_ram_ok[i] ? sv_ram[i] : sv_zero, SV_BLK);
        FILE *f = fopen(sv_path, "wb");
        if (f) { if (fwrite(blob, sizeof blob, 1, f) == 1) ok = 1; fclose(f); }
    }
#endif
    sv_ok = ok;
}
static void sv_save(void)
{
    sv_st_pack();
    SV.clean[0] = lv_full & 255; SV.clean[1] = (lv_full >> 8) & 255; SV.gab[0] = gb_full & 255; SV.gab[1] = (gb_full >> 8) & 255;
    SV.flags = (u8)((skater_sel & 7) | (ending_seen ? 8 : 0));
    SV.skdone[0] = sk_done & 255; SV.skdone[1] = (sk_done >> 8) & 255; SV.skdone[2] = (sk_done >> 16) & 255;
    SV.magic = SV_MAGIC_V2 + 1; SV.crc = sv_crc_of(&SV);
    if (activeSlot < 0 || activeSlot >= SV_SLOTS) activeSlot = 0;
    memset(sv_ram[activeSlot], 0, SV_BLK); memcpy(sv_ram[activeSlot], &SV, sizeof SV); sv_ram_ok[activeSlot] = 1;
    sv_summary(activeSlot);
    sv_persist();
}
static void sv_erase_slot(int i)
{
    if (i < 0 || i >= SV_SLOTS) return;
    memset(sv_ram[i], 0, SV_BLK); sv_ram_ok[i] = 0; memset(&slotInfo[i], 0, sizeof slotInfo[i]);
    sv_persist();
}
static int sv_migrate_block(const u8 *b)
{
    memcpy(&SV, b, sizeof SV);
    if (SV.magic == SV_MAGIC_V2 + 1 && SV.crc == sv_crc()) return 1;
    if (sv_from_v2(b)) return 1;
    if (sv_from_v1(b)) return 1;
    return sv_from_old(b);
}
static int sv_slot_adopt(int i)   /* keep a current record, or convert a 61-byte v2 slot in place */
{
    if (sv_rec_ok(sv_ram[i])) { sv_ram_ok[i] = 1; return 1; }
    if (sv_from_v2(sv_ram[i])) { memset(sv_ram[i], 0, SV_BLK); memcpy(sv_ram[i], &SV, sizeof SV); sv_ram_ok[i] = 1; return 1; }
    return 0;
}
static void sv_scan(void)
{
    memset(sv_ram_set, 0, SV_BLK); memset(sv_ram, 0, sizeof sv_ram); memset(sv_ram_ok, 0, sizeof sv_ram_ok);
    memset(slotInfo, 0, sizeof slotInfo); activeSlot = 0;
    int got_set = 0, old_slot = 0;
#ifdef __NDS__
    if (sv_media & 1) {
        static u8 buf[SV_BLK];
        sv_chip_read(sv_type, SV_OFF, buf, SV_BLK);
        if (sv_set_unpack(buf)) {
            got_set = 1;
            for (int i = 0; i < SV_SLOTS; i++) { sv_chip_read(sv_type, sv_slot_addr(i), sv_ram[i], SV_BLK); sv_slot_adopt(i); }
        } else {
            sv_chip_read(sv_type, SV_OFF, buf, SV_BLK);
            if (sv_migrate_block(buf)) { old_slot = 1; memcpy(sv_ram[0], &SV, sizeof SV); sv_ram_ok[0] = 1; activeSlot = 0; }
        }
    }
    if (!got_set && old_slot == 0 && (sv_media & 2) && sv_path[0]) {
        static u8 blob[SV_BLK * (SV_SLOTS + 1)];
        FILE *f = fopen(sv_path, "rb");
        if (f) { size_t n = fread(blob, 1, sizeof blob, f); fclose(f);
            if (n >= SV_BLK && sv_set_unpack(blob)) {
                got_set = 1;
                for (int i = 0; i < SV_SLOTS; i++) if (n >= SV_BLK * (i + 2)) { memcpy(sv_ram[i], blob + SV_BLK * (i + 1), SV_BLK); sv_slot_adopt(i); }
            } else if (n >= sizeof(SvOld)) {
                static u8 mb[SV_BLK]; memset(mb, 0, SV_BLK); memcpy(mb, blob, n < SV_BLK ? n : SV_BLK);
                if (sv_migrate_block(mb)) { old_slot = 1; memcpy(sv_ram[0], &SV, sizeof SV); sv_ram_ok[0] = 1; activeSlot = 0; }
            }
        }
    }
#endif
    for (int i = 0; i < SV_SLOTS; i++) sv_summary(i);
    if (old_slot) sv_persist();                                   /* move the single old record into the slots layout */
}
void skate_save_path(int argc, char **argv)
{
    sv_path[0] = 0; sv_ok = 0;
#ifdef __NDS__
    if (argc >= 1 && argv && argv[0] && strlen(argv[0]) >= 4 && strlen(argv[0]) < 250) { strcpy(sv_path, argv[0]); char *dot = strrchr(sv_path, '.'); if (dot) strcpy(dot, ".sav"); else strcat(sv_path, ".sav"); }
#endif
}
/* Find somewhere to keep the career: the cart's backup chip first, the SD card file only as a fallback. The fallback
 * runs the DLDI driver on the ARM9 (DLDI_MODE_ARM9): in auto mode a driver that advertises ARM7 support is handed to the
 * ARM7, and this ROM's ARM7 is the kit's own (sound and pad mailbox only), so the ARM9 waited for a driver that never
 * started: that is the freeze this game had. No chip and no card leaves the career in RAM and says so on the stats page. */
void skate_save_open(void)
{
    sv_ok = 0; sv_type = 0; sv_media = 0;
#ifdef __NDS__
    int t = cardEepromGetType();
    if (t >= 1 && t <= 3 && cardEepromGetSize() >= SV_BLK * (SV_SLOTS + 1)) { sv_type = t; sv_media = 1; }
    else {
        if (!sv_path[0]) strcpy(sv_path, "/glorified_crew.sav");
        dldiSetMode(DLDI_MODE_ARM9);
        if (sv_path[0] && fatInitDefault()) sv_media = 2;
    }
    sv_ok = sv_media != 0;
#endif
}
// smoothed pose scalars
static float s_ph = 0.85f, s_hipB = 20, s_hipF = 30, s_spread = 10;
static Motion sk_m;
static int best_combo, best_grind, best_manual, best_spin, gframes, mframes, goal_done[3];
/* ---- storyboard scenes (intro + title): their own small display lists, camera and extras, so the park is untouched */
static int scene;                          /* 0 = the park, 1 = pool rim, 2 = Bada Bing, 3 = pork store (title) */
static int cam_on, hide_rider;
static float cam_p[3], cam_t[3], scene_t;
static const u32 *dl_scene[5];
static u32 scene_pool[3][30000];
static void scene_extras(void);
static int cs_play, cs_mode, cs_line, cs_t;     /* level-opening cut scene: on, level+1, dialogue line, frame in the line */
static void extras_level_cutscene(void);
static void extras_street(void);
static void make_dancers(void);
/* ---- extras on top of a level's data: wedge ramps (kickers, escalators), floor decks, solid blocks and jumpable gaps.
 * The park data format carries rails, ramps and two blocks; these are added in code per level (xtras_setup) so every level gets
 * jumps over water channels and vert-height gaps, and the mall gets its second floor. */
typedef struct { float x0, z0, x1, z1, h; u8 floor; } XBox;                        /* floor=1: a deck to ride on, with clearance underneath */
typedef struct { float xa, xb, za, zb, ya, yb; u8 axis, lv; s8 esc; } XWedge;     /* height ya at the low coordinate, yb at the high one; axis 0 runs along z, 1 along x; lv = launch speed x100 off the high edge */
typedef struct { float x0, z0, x1, z1, rx, rz; const char *name; int pts; u8 pit; } XGap;
static XBox XB[64]; static XWedge XW[12]; static XGap XG[6];
static int nXB, nXW, nXG, is_mall, gap_in = -1, mall_drop;
static int is_prison, is_mountain, is_cinema, is_leather, is_room, is_new;   /* WP-7.150 unlockable levels (CAMP_I 5..8): indoors (room), any new level (new) */
static float sbase(float z) { return is_mountain ? (AZ - z) * 0.11f : 0; }   /* Mountain Trail: the whole ground tilts downhill toward +z */
static const float IVY[3][4] = { { -15.0f, -7.0f, -7.0f, 0.0f }, { 6.0f, 3.0f, 14.0f, 11.0f }, { -7.0f, 13.0f, 0.0f, 20.0f } };   /* poison ivy patches (x0,z0,x1,z1) */
static float xw_h(const XWedge *w, float x, float z, float *g)
{
    float c = w->axis ? x : z, ca = w->axis ? w->xa : w->za, cb = w->axis ? w->xb : w->zb, t = (c - ca) / (cb - ca);
    if (t < 0) t = 0; if (t > 1) t = 1; if (g) *g = (w->yb - w->ya) / (cb - ca);
    return w->ya + (w->yb - w->ya) * t;
}
static int xw_at(float x, float z)
{
    for (int i = 0; i < nXW; i++) { const XWedge *w = &XW[i]; if (x > w->xa && x < w->xb && z > w->za && z < w->zb) return i; }
    return -1;
}
static int in_pit(float x, float z) { for (int i = 0; i < nXG; i++) if (XG[i].pit && x > XG[i].x0 && x < XG[i].x1 && z > XG[i].z0 && z < XG[i].z1) return i + 1; return 0; }
static int in_gap(float x, float z) { for (int i = 0; i < nXG; i++) if (x > XG[i].x0 && x < XG[i].x1 && z > XG[i].z0 && z < XG[i].z1) return i + 1; return 0; }
static void xw_add(float xa, float xb, float za, float zb, float ya, float yb, int axis, int lv, int esc)
{ if (nXW < 12) XW[nXW++] = (XWedge){ xa, xb, za, zb, ya, yb, (u8)axis, (u8)lv, (s8)esc }; }
/* a channel across the lane with a kicker on each side: jump it for the bonus, short of it and you are in the water */
static void gap_x(float xa, float xb, float za, float zb, const char *name, int pts, float h, float len, int lv)
{
    if (nXG >= 6) return;
    XG[nXG++] = (XGap){ xa, za, xb, zb, xa - len - 0.7f, (za + zb) * 0.5f, name, pts, 1 };
    xw_add(xa - len, xa, za, zb, 0, h, 1, lv, 0); xw_add(xb, xb + len, za, zb, h, 0, 1, lv, 0);
}
static void xtras_setup(void)
{
    nXB = nXW = nXG = 0; gap_in = -1; mall_drop = 0;
    is_mall = CAMP_N && CAMP_I == 4; is_prison = CAMP_N && CAMP_I == 5; is_mountain = CAMP_N && CAMP_I == 6;
    is_cinema = CAMP_N && CAMP_I == 7; is_leather = CAMP_N && CAMP_I == 8;
    is_room = is_mall || is_cinema || is_leather; is_new = is_mall || is_prison || is_mountain || is_cinema || is_leather;
    if (!CAMP_N) return;
    switch (CAMP_I) {
    /* The gaps are placed clear of the level's tall spine. The driveway gap used to run from x 1.6 to 5.0 at z 8.2..13.5,
     * and its run-up wedge (-1.4..1.6) sat on top of North Caldwell's 2.8 m spine (x -6..6, z 8.4..15.6): two ramps in
     * the same place, so you hit a 0.7 m bump halfway up the big one. It is out in the clear lane at x 9.4..12.8 now. */
    case 0: gap_x(9.4f, 12.8f, 8.2f, 13.5f, "DRIVEWAY GAP", 600, 0.7f, 3.0f, 17); break;
    case 1: gap_x(10.5f, 13.9f, -13.0f, -5.2f, "DELI ALLEY GAP", 700, 0.8f, 2.8f, 18); break;  /* was x 5.2..8.6: its run-up wedge clipped the ramp at (0,-6) */
    case 2: gap_x(4.5f, 7.9f, 7.2f, 11.8f, "STAGE DOOR GAP", 800, 0.8f, 2.8f, 18);
            gap_x(10.0f, 14.0f, -12.6f, -8.6f, "VERT GAP", 2000, 1.5f, 2.6f, 27); break;   /* was x -3..3 z -11.5..-7, on top of the spine at (0,-12) */
    case 3: gap_x(4.0f, 7.4f, 8.4f, 11.6f, "TRUCK YARD GAP", 800, 0.8f, 2.8f, 18);     /* was x -2.2..1.6, on the spine at (-6,12); z stops short of the crate stack at z 12..16 */
            gap_x(-8.0f, -2.0f, -13.2f, -10.8f, "VERT GAP", 2000, 1.5f, 2.6f, 27); break;
    case 4: {
        const float D = 3.2f;
        /* Open-to-below balconies run along both sides of the concourse and over the shops; the middle is open to the skylight. */
        XB[nXB++] = (XBox){ -14.6f, -19.0f, -8.6f, 25.8f, D, 1 }; XB[nXB++] = (XBox){ 8.6f, -19.0f, 14.6f, 25.8f, D, 1 };
        /* Solid shop blocks behind the storefronts, the food court side walls and the entrance wall keep the skater inside the building. */
        XB[nXB++] = (XBox){ -37.0f, -19.0f, -14.6f, 25.8f, 8.0f, 0 }; XB[nXB++] = (XBox){ 14.6f, -19.0f, 37.0f, 25.8f, 8.0f, 0 };
        XB[nXB++] = (XBox){ -37.0f, -32.0f, -25.5f, -19.0f, 8.0f, 0 }; XB[nXB++] = (XBox){ 25.5f, -32.0f, 37.0f, -19.0f, 8.0f, 0 };
        XB[nXB++] = (XBox){ -26.0f, -33.0f, 26.0f, -31.8f, 8.0f, 0 }; XB[nXB++] = (XBox){ -37.0f, -33.0f, -25.5f, -32.0f, 8.0f, 0 }; XB[nXB++] = (XBox){ 25.5f, -33.0f, 37.0f, -32.0f, 8.0f, 0 };
        XB[nXB++] = (XBox){ -37.0f, 25.8f, 37.0f, 33.0f, 8.0f, 0 };
        for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 2; k++) { float px = s * 8.9f, pz = k ? 7.0f : -11.0f; XB[nXB++] = (XBox){ px - 0.28f, pz - 0.28f, px + 0.28f, pz + 0.28f, 2.92f, 0 }; }   /* columns */
        XB[nXB++] = (XBox){ -2.4f, -3.4f, 2.4f, 1.4f, 0.55f, 0 };                                  /* the fountain basin */
        xw_add(-1.6f, 1.6f, 1.8f, 5.2f, 0.85f, 0, 0, 20, 0); xw_add(-1.6f, 1.6f, -7.0f, -3.8f, 0, 0.85f, 0, 20, 0);   /* a kicker on each side of it */
        XG[nXG++] = (XGap){ -2.4f, -3.4f, 2.4f, 1.4f, -6.5f, -1.0f, "FOUNTAIN JUMP", 1500, 0 };
        /* Paired escalators: an up and a down on each side, climbing from the concourse floor at z 20.5 to the balcony at z 12.5. */
        xw_add(-13.9f, -11.7f, 12.5f, 20.5f, D, 0, 0, 0, -1); xw_add(-11.3f, -9.1f, 12.5f, 20.5f, D, 0, 0, 0, 1);
        xw_add(9.1f, 11.3f, 12.5f, 20.5f, D, 0, 0, 0, -1); xw_add(11.7f, 13.9f, 12.5f, 20.5f, D, 0, 0, 0, 1);
        break; }
    case 5: {   /* New Jersey State Penitentiary: raised concrete pool deck round a drained bowl, weight bench gap */
        XB[nXB++] = (XBox){ -22.0f, -8.0f, -18.0f, 12.0f, 0.8f, 0 }; XB[nXB++] = (XBox){ -2.0f, -8.0f, 2.0f, 12.0f, 0.8f, 0 };
        XB[nXB++] = (XBox){ -18.0f, -8.0f, -2.0f, -4.0f, 0.8f, 0 }; XB[nXB++] = (XBox){ -18.0f, 8.0f, -2.0f, 12.0f, 0.8f, 0 };
        xw_add(-12.0f, -8.0f, 12.0f, 15.5f, 0.8f, 0.0f, 0, 0, 0);        /* ramp up onto the deck */
        xw_add(7.0f, 10.0f, -2.0f, 2.0f, 0.0f, 1.0f, 1, 24, 0);          /* kicker over the weight bench */
        XG[nXG++] = (XGap){ 10.0f, -2.0f, 16.0f, 2.0f, 6.5f, -5.0f, "WEIGHT BENCH GAP", 2000, 0 };
        break; }
    case 6:     /* Mountain Trail: kicker over the SUV at the bottom (Chris rides inside): INTERIOR DECORATOR GAP */
        xw_add(-3.0f, 3.0f, 21.0f, 24.6f, 0.0f, 1.3f, 0, 28, 0);
        XB[nXB++] = (XBox){ -2.2f, 25.5f, 2.2f, 30.2f, 1.75f, 0 };
        XG[nXG++] = (XGap){ -2.6f, 24.8f, 2.6f, 30.6f, 0.0f, 34.0f, "INTERIOR DECORATOR GAP", 2500, 0 };
        break;
    case 7:     /* Movie Theater: kicker at z -4..0, gap over the audience z -15..-4.4, seat benches along the sides and back */
        xw_add(-4.0f, 4.0f, -4.0f, 0.0f, 1.3f, 0.0f, 0, 26, 0);
        XG[nXG++] = (XGap){ -7.5f, -15.0f, 7.5f, -4.4f, 0.0f, 20.0f, "MOVIE DEBUT GAP", 2500, 1 };
        XB[nXB++] = (XBox){ -26.0f, 3.0f, -9.0f, 5.0f, 0.55f, 0 }; XB[nXB++] = (XBox){ 9.0f, 3.0f, 26.0f, 5.0f, 0.55f, 0 };
        XB[nXB++] = (XBox){ -26.0f, 8.0f, -9.0f, 10.0f, 0.55f, 0 }; XB[nXB++] = (XBox){ 9.0f, 8.0f, 26.0f, 10.0f, 0.55f, 0 };
        XB[nXB++] = (XBox){ -26.0f, -26.0f, 26.0f, -24.0f, 0.55f, 0 };
        break;
    case 8:     /* Leather and Lace: bar counter, raised stage, dance floor in the middle */
        XB[nXB++] = (XBox){ -26.0f, -12.0f, -22.0f, 12.0f, 1.05f, 0 };
        XB[nXB++] = (XBox){ 16.0f, 0.0f, 30.0f, 14.0f, 0.6f, 0 };
        xw_add(12.0f, 16.0f, 4.0f, 8.0f, 0.0f, 0.6f, 1, 0, 0);
        break;
    }
}
static float surf(float x, float z, float *gx, float *gz)          // ground height under (x, z) and its slope
{
    float az = fabsf(z), sgn = z < 0 ? -1.0f : 1.0f, qh = PK->qh; *gx = 0; *gz = 0;
    if (scene) return 0;                                       /* the storyboard scenes are flat */
    if (is_prison && x > -18.0f && x < -2.0f && z > -4.0f && z < 8.0f) {   /* the drained pool bowl: 0 at the middle, 0.8 m at the rim */
        float bx = (x + 10.0f) / 8.0f, bz = (z - 2.0f) / 6.0f, q = bx * bx + bz * bz;
        if (q < 1.0f) { *gx = 0.025f * (x + 10.0f); *gz = 0.04444f * (z - 2.0f); return 0.8f * q; }
    }
    float srel = sy - sbase(z);                                /* mountain: structure heights are relative to the slope under the skater */
    if (qh > 0) {
        if (az >= AZ - 4.2f && az < AZ - 2.2f) { float u = (az - (AZ - 4.2f)) * 0.5f; if (u > 0.985f) u = 0.985f; float r = sqrtf(1 - u * u); *gz = sgn * (qh * 0.5f) * u / r; return sbase(z) + qh * (1 - r); }
        if (az >= AZ - 2.2f) return sbase(z) + qh;
    }
    float best = 0;
    for (int oi = 0; oi < PK->nobs; oi++) { const Obst *o = &PK->obs[oi]; if (x > o->x0 && x < o->x1 && z > o->z0 && z < o->z1 && o->h > best) best = o->h; }   /* land on top of a block instead of falling into it */
    for (int i = 0; i < nXB; i++) { const XBox *b = &XB[i]; if (x > b->x0 && x < b->x1 && z > b->z0 && z < b->z1 && b->h > best && (b->floor != 1 || srel >= b->h - 0.7f)) best = b->h; }
    for (int i = 0; i < nXW; i++) { const XWedge *w = &XW[i]; if (x > w->xa && x < w->xb && z > w->za && z < w->zb) { float g, h = xw_h(w, x, z, &g); if (h > best) { best = h; if (w->axis) *gx = g; else *gz = g; } } }
    for (int i = 0; i < PK->nramp; i++) {
        const Ramp *r = &PK->ramp[i]; float dx = x - r->x, dz = z - r->z, adz = fabsf(dz);
        if (fabsf(dx) >= r->hw || adz >= r->hd) continue;
        float h, g;
        if (r->kind == 0) { h = r->h * (1 - adz / r->hd); g = r->h / r->hd; }
        else { float td = r->hd * 0.4f; if (adz < td) { h = r->h; g = 0; } else { h = r->h * (r->hd - adz) / (r->hd - td); g = r->h / (r->hd - td); } }
        if (h >= best) { best = h; *gz = (dz < 0 ? 1.0f : -1.0f) * g; }
    }
    if (is_mountain) { *gz -= 0.11f; return best + sbase(z); }
    return best;
}

// ---- sound effects (ARM7 mailbox voices: 12-13 square, 14 noise; the music engine owns the rest)
static int sfx_roll_on, sfx_grind_on, sfx_t;
/* Effects sit well under the music: they were at full volume (rolling hiss, bail crash) and drowned the MIDI songs. */
/* Every one-shot gets a cut-off timer (service runs once per drawn frame from skate_draw): PSG blips and noise bursts were started
 * and never stopped, so the last trick blip or landing crash rang on until another sound replaced it - the "constant ringing". */
static int blip_t[2], noise_t, blip_rr, blip_v[2];
/* Beeps: a quiet, lower, fading tone (the old full-volume square at 1-2.6 kHz was the "little annoying beeps"). */
static void sfx_blip(int hz, int vol) { blip_rr ^= 1; blip_t[blip_rr] = 6; while (hz > 700) hz >>= 1; blip_v[blip_rr] = vol / 5; snd_psg_ch(12 + blip_rr, 2, hz, blip_v[blip_rr], 64); }
static void sfx_noise(int hz, int vol) { noise_t = vol > 100 ? 12 : 5; if (hz > 1500) hz = 1500; snd_noise_ch(14, hz, vol / 5, 64); }
static void sfx_svc(void) { for (int i = 0; i < 2; i++) if (blip_t[i] > 0) { if (--blip_t[i] == 0) snd_stop(12 + i); else snd_vol(12 + i, blip_v[i] * blip_t[i] / 6); } if (noise_t > 0 && --noise_t == 0) snd_stop(14); }
static void sfx_stop_loop(void) { if (sfx_roll_on || sfx_grind_on) snd_stop(14); sfx_roll_on = sfx_grind_on = 0; }
static void sfx_loop(int rolling, int grinding, float speed)         // called every frame: wheels on the ground / sparks on a rail
{
    int want_roll = rolling && speed > 0.03f, want_grind = grinding;
    if (!want_roll && !want_grind) { sfx_stop_loop(); return; }
    if ((want_grind && !sfx_grind_on) || (want_roll && !sfx_roll_on)) { sfx_noise(want_grind ? 1400 : 500, want_grind ? 40 : 14); noise_t = 0; sfx_grind_on = want_grind; sfx_roll_on = want_roll; }
    else if ((++sfx_t & 3) == 0) { int hz = want_grind ? 1300 + (int)(speed * 500) : 450 + (int)(speed * 300); snd_pitch(14, hz); snd_vol(14, want_grind ? 9 : 2 + (int)(speed * 6)); }
}
static void add_trick(const char *name, int pts)
{
    sfx_blip(520 + combo_n * 70, 80);
    {   /* THPS: the same trick again in one combo is worth 100%, 75%, 50%, then 25% */
        unsigned h = 5381; for (const char *p = name; *p; p++) h = h * 33 + (unsigned char)*p;
        int k = 0; while (k < rep_c && rep_h[k] != h) k++;
        if (k == rep_c && rep_c < 24) { rep_h[rep_c] = h; rep_n[rep_c++] = 0; }
        int r = k < 24 ? rep_n[k]++ : 3; if (r > 3) r = 3; pts = pts * (4 - r) / 4;
    }
    if (sw) pts += pts / 10;   /* switch stance: a small bonus (10%) */
    snprintf(call_name, sizeof call_name, "%s", name); call_pts = pts; call_t = 100; call_bank = 0;   /* show the move as it is recognised */
    special += pts / 22 + 1; if (special > 100) special = 100;   /* the meter fills as tricks are done, not when they are banked */
    combo_pts += pts; combo_n++; if (combo_n > best_combo) best_combo = combo_n;
    if (strlen(combo_str) + strlen(name) + 4 < sizeof combo_str) { if (combo_str[0]) strcat(combo_str, " + "); strcat(combo_str, name); }
    else strcpy(combo_str, name);
}
static void add_misc(int n) { const Trick *t = trick_nth(TT_MISC, n); if (t) add_trick(t->name, t->pts); }   /* the 24 misc rows of the move book */
static void say(const char *s) { strcpy(msg, s); msg_t = 120; }
static void bank(void)
{
    if (!combo_n) return;
    int total = combo_pts * combo_n; sfx_blip(880, 90); sfx_blip(1320, 90);
    score += total;
    char b[48]; sprintf(b, "%d x %d = %d", combo_pts, combo_n, total); say(b);
    combo_pts = combo_n = 0; combo_str[0] = 0; rep_c = 0; bank_t = 0; land_win = 0; ln_air = 0;
}
static void board_reset(void) { for (int i = 0; i < 3; i++) bt[i] = bc[i] = 0; flip_comp[0] = flip_comp[1] = flip_comp[2] = 0; board_lift = 0; board_pitch_extra = 0; flip_n = 0; flip_t = 0; flip_kind = 0; }
static void bail(void)
{
    wr_t = 0; if (!FEEL.shake_decay) feel_init(&FEEL); feel_hit(&FEEL, 0, 0.5f);
    { int ah = air_t; bail_getup = 15 + (ah > 40 ? 20 : ah / 2); if (bail_getup > 35) bail_getup = 35; bail_tot = 22 + 20 + bail_getup; }   /* bail chain: tumble 22, lie 20, get up 15-35 scaled by the fall */
    sfx_stop_loop(); sfx_noise(700, 127); sfx_blip(110, 100); bail_t = bail_tot; combo_pts = combo_n = 0; combo_str[0] = 0; grind = -1; grab = 0; manual = 0; air = 0; vert = 0; flip_kind = 0;
    spin = 0; spin_acc = 0; air_last[0] = 0;   /* a bail loses the air spin and the built-up spin rate too */
    bx_w = sx; by_w = sy + 0.1f; bz_w = sz; bvx = sinf(yaw / DEG) * spd * 1.3f; bvz = cosf(yaw / DEG) * spd * 1.3f; bvy = 0.12f; bspin = 14;
    vy = 0; special = 0; rep_c = 0; bank_t = rev_t = 0; land_win = 0; ln_air = 0; land_t = 0; was_manual = 0; say("BAIL!");   /* THPS: a bail loses the combo and empties the special meter */ sk_m.init = 0; gap_in = -1;
    sw = 0; air_att = 0; air_lv = lv_t = q180_t = qtap_dir = qtap_t = xfer_spine = xfer_hip = xfer_done = crouch_t = 0;
    snprintf(call_name, sizeof call_name, "BAIL!"); call_pts = 0; call_t = 100; call_bank = 2;   /* top-screen callout clears the combo */ mall_drop = 0;
}
/* ---- the four show locations: 0 North Caldwell, 1 Satriale's, 2 Bada Bing, 3 Waste Management.
 * These used to be one low building against each side wall, which only entered frame when the follow camera swung
 * toward the wall - in normal play the neighbourhood never read. Each one now stands past the end of the park the
 * skater faces at spawn, wide and tall enough to rise over the wall, so it is in shot from the default riding camera
 * (the camera follows behind the skater, so "ahead at spawn" is "in the middle of the view" until the first trick).
 * The park is a packed display list of raw vertices, so transforms issued while recording are ignored: the anchor and
 * the two facade axes are baked into the coordinates here. */
static float lmx, lmz;               /* anchor: the middle of the facade's front line, past the end of the park */
static float lux, luz;               /* u axis: along the facade (across the way the skater faces) */
static float lvx, lvz;               /* v axis: away from the park (the building's depth) */
static float lm_su = 1, lm_sh = 1;    /* the building is authored 9 m wide and 5.6 m tall, then scaled to fit */
static const struct { char c; unsigned char r[7]; } GLY5[] = {
    { 'A', { 14, 17, 17, 31, 17, 17, 17 } }, { 'B', { 30, 17, 17, 30, 17, 17, 30 } }, { 'D', { 30, 17, 17, 17, 17, 17, 30 } },
    { 'E', { 31, 16, 16, 30, 16, 16, 31 } }, { 'G', { 14, 17, 16, 23, 17, 17, 14 } }, { 'I', { 31, 4, 4, 4, 4, 4, 31 } },
    { 'K', { 17, 18, 20, 24, 20, 18, 17 } }, { 'L', { 16, 16, 16, 16, 16, 16, 31 } }, { 'N', { 17, 25, 21, 19, 17, 17, 17 } },
    { 'O', { 14, 17, 17, 17, 17, 17, 14 } }, { 'P', { 30, 17, 17, 30, 16, 16, 16 } }, { 'R', { 30, 17, 17, 30, 20, 18, 17 } },
    { 'S', { 15, 16, 16, 14, 1, 1, 30 } }, { 'C', { 14, 17, 16, 16, 16, 17, 14 } }, { 'F', { 31, 16, 16, 30, 16, 16, 16 } }, { 'H', { 17, 17, 17, 31, 17, 17, 17 } },
    { 'M', { 17, 27, 21, 21, 17, 17, 17 } }, { 'U', { 17, 17, 17, 17, 17, 17, 14 } }, { 'W', { 17, 17, 17, 21, 21, 27, 17 } }, { 'Y', { 17, 17, 10, 4, 4, 4, 4 } }, { 'Z', { 31, 1, 2, 4, 8, 16, 31 } }, { '-', { 0, 0, 0, 31, 0, 0, 0 } }, { 'T', { 31, 4, 4, 4, 4, 4, 4 } }, { '\'', { 4, 4, 8, 0, 0, 0, 0 } },
};
static int txt_lm;                       /* 1: lettering goes on the landmark's facade (building axes), 0: flat in world x/y/z */
static int txt_mir;                      /* 1: mirror flat lettering left to right (a wall on the +z end is seen from behind) */
static float txt_cx;
static void TV(float x, float y, float z);
static void sign_text(float cx, float y0, float z, float cell, const char *s, int r, int g, int b)
{
    int n = strlen(s); float x = cx - (n * 6 - 1) * cell * 0.5f; txt_cx = cx;
    BIND(0); BEGIN(GL_QUADS); C(r, g, b);
    for (int i = 0; s[i]; i++, x += 6 * cell) {
        const unsigned char *rw = 0;
        for (unsigned k = 0; k < sizeof GLY5 / sizeof GLY5[0]; k++) if (GLY5[k].c == s[i]) rw = GLY5[k].r;
        if (!rw) continue;
        for (int row = 0; row < 7; row++) {
            float y = y0 + (6 - row) * cell; int bit = 0;
            while (bit < 5) {
                if (!((rw[row] >> (4 - bit)) & 1)) { bit++; continue; }
                int e = bit; while (e < 5 && ((rw[row] >> (4 - e)) & 1)) e++;
                float xa = x + bit * cell, xb = x + e * cell;
                TV(xa, y, z); TV(xb, y, z); TV(xb, y + cell, z); TV(xa, y + cell, z);
                bit = e;
            }
        }
    }
    END();
}
static void TV(float x, float y, float z)
{
    if (!txt_lm) { V(txt_mir ? 2 * txt_cx - x : x, y, z); return; }
    float u = (2 * txt_cx - x) * lm_su;                     /* the viewer faces +v, so his right is -u */
    V(lmx + lux * u + lvx * z, y * lm_sh, lmz + luz * u + lvz * z);
}
/* A collectible letter: the 5x7 glyph as stacked layers (dark rim, gold body, bright face) so it reads as a chunky extruded letter. */
static void letter3d(char ch, float cell)
{
    const unsigned char *rw = 0;
    for (unsigned k = 0; k < sizeof GLY5 / sizeof GLY5[0]; k++) if (GLY5[k].c == ch) rw = GLY5[k].r;
    if (!rw) return;
    static const struct { float z, g; int r, gg, b; } L[5] = { { -0.06f, 1, 255, 244, 150 }, { -0.03f, 1, 232, 180, 24 }, { 0.0f, 1, 90, 50, 6 }, { 0.03f, 1, 232, 180, 24 }, { 0.06f, 1, 255, 244, 150 } };
    BIND(0); BEGIN(GL_QUADS);
    for (int l = 0; l < 5; l++) {
        C(L[l].r, L[l].gg, L[l].b); float e = l == 2 ? cell * 0.16f : 0, x = -2.5f * cell, y0 = -3.5f * cell;
        for (int row = 0; row < 7; row++) {
            float y = y0 + (6 - row) * cell; int bit = 0;
            while (bit < 5) {
                if (!((rw[row] >> (4 - bit)) & 1)) { bit++; continue; }
                int en = bit; while (en < 5 && ((rw[row] >> (4 - en)) & 1)) en++;
                float xa = x + bit * cell - e, xb = x + en * cell + e, ya = y - e, yb = y + cell + e, z = L[l].z;
                if (l == 0 || l == 4) { xa += cell * 0.12f; xb -= cell * 0.12f; ya += cell * 0.12f; yb -= cell * 0.12f; }
                V(xa, ya, z); V(xb, ya, z); V(xb, yb, z); V(xa, yb, z);
                bit = en;
            }
        }
    }
    END();
}
static void mb(float u0, float y0, float v0, float u1, float y1, float v1, int r, int g, int b)
{
    u0 *= lm_su; u1 *= lm_su; y0 *= lm_sh; y1 *= lm_sh;
    float xa = lmx + lux * u0 + lvx * v0, za = lmz + luz * u0 + lvz * v0;
    float xb = lmx + lux * u1 + lvx * v1, zb = lmz + luz * u1 + lvz * v1;
    box(xa < xb ? xa : xb, y0, za < zb ? za : zb, xa < xb ? xb : xa, y1, za < zb ? zb : za, r, g, b);
}
/* The landmark is project data now ('SKLM', written by kit/nrkit.js from each level's landmark): three colours,
 * where it stands relative to the spawn, its frontage and height, and which decoration to build. These four rows are
 * only the fallback for a ROM with no SKLM section - they are the buildings the game shipped with. */
static unsigned char LM_W[4][3] = { { 198, 190, 172 }, { 152, 96, 78 }, { 62, 56, 78 }, { 96, 118, 104 } };  /* walls */
static unsigned char LM_R[4][3] = { { 124, 62, 54 }, { 236, 226, 200 }, { 220, 66, 210 }, { 226, 196, 70 } };  /* roof / fascia */
static unsigned char LM_D[4][3] = { { 120, 86, 52 }, { 154, 122, 82 }, { 252, 206, 120 }, { 92, 92, 98 } };  /* lit door */
static float LM_AHEAD[4] = { 4, 4, 4, 4 }, LM_SIDE[4] = { 7, 7, 7, 7 };
static float LM_WID[4] = { 9, 9, 9, 9 }, LM_HGT[4] = { 5.6f, 5.6f, 5.6f, 5.6f };
static int LM_DEC[4] = { 0, 1, 2, 3 };                 /* 0 corner house, 1 pork store, 2 club, 3 depot */
/* 'SKLM': count, version, then 40-byte records - name[16], wall rgb, roof rgb, door rgb, ahead i16 (m x10),
 * side i16 (m x10), width u8 (m x10), height u8 (m x10), decoration u8, eight reserved bytes. */
static void load_landmarks(void)
{
    const NrgHeader *H = (const NrgHeader *)nr_gamedata; if (!H->used) return;
    for (unsigned i = 0; i < H->count; i++) if (!memcmp(H->sec[i].id, "SKLM", 4)) {
        const unsigned char *p = nr_gamedata + H->sec[i].off; unsigned n = H->sec[i].size;
        int c = n < 4 ? 0 : p[0]; if (c > 4) c = 4;
        for (int k = 0; k < c; k++) {
            int o = 4 + k * 40; if ((unsigned)(o + 40) > n) break;
            for (int j = 0; j < 3; j++) { LM_W[k][j] = p[o + 16 + j]; LM_R[k][j] = p[o + 19 + j]; LM_D[k][j] = p[o + 22 + j]; }
            LM_AHEAD[k] = (short)(p[o + 25] | (p[o + 26] << 8)) / 10.0f;
            LM_SIDE[k] = (short)(p[o + 27] | (p[o + 28] << 8)) / 10.0f;
            LM_WID[k] = p[o + 29] / 10.0f; LM_HGT[k] = p[o + 30] / 10.0f; LM_DEC[k] = p[o + 31] & 3;
        }
        return;
    }
}
static void landmark_body(int which)
{
    const unsigned char *c = LM_W[which & 3], *r = LM_R[which & 3], *d = LM_D[which & 3];
    int decor = LM_DEC[which & 3];
    lm_su = LM_WID[which & 3] / 9.0f; lm_sh = LM_HGT[which & 3] / 5.6f;
    mb(-4.5f, 0, 0, 4.5f, 5.6f, 2.2f, c[0], c[1], c[2]);                      /* the place itself */
    mb(-4.9f, 5.6f, -0.3f, 4.9f, 6.6f, 2.5f, r[0], r[1], r[2]);               /* roof / fascia, overhanging the front */
    mb(-2.2f, 0, -0.2f, -0.6f, 2.9f, -0.02f, 24, 22, 20);                             /* doorway, dark */
    mb(-2.0f, 0, -0.24f, -0.8f, 2.6f, -0.12f, d[0], d[1], d[2]);                       /* door panel, lit */
    mb(-4.2f, 1.3f, -0.2f, -2.5f, 3.4f, -0.02f, 30, 32, 36);                             /* left window frame */
    mb(-3.9f, 1.5f, -0.24f, -2.8f, 3.2f, -0.12f, 200, 238, 250);                         /* left window, lit */
    mb(0.2f, 1.4f, -0.2f, 2.2f, 3.3f, -0.02f, 30, 32, 36);                               /* right window frame */
    mb(0.5f, 1.6f, -0.24f, 1.9f, 3.1f, -0.12f, 200, 238, 250);                           /* right window, lit */
    if (decor == 1) {
        for (int i = 0; i < 6; i++)                                                    /* pork-store striped awning band */
            mb(-4.2f + i * 1.4f, 2.9f, -0.42f, -2.8f + i * 1.4f, 3.8f, -0.02f,
               (i & 1) ? 236 : 190, (i & 1) ? 236 : 44, (i & 1) ? 232 : 44);
        mb(-2.9f, 3.9f, -0.3f, 2.9f, 4.9f, -0.02f, 240, 236, 228);                       /* sign board */
        mb(-2.1f, 4.05f, -0.36f, 2.1f, 4.7f, -0.08f, 226, 132, 150);                     /* sign lettering */
        mb(-4.6f, 0, -1.0f, -3.9f, 1.1f, 3.0f, 154, 122, 82);                          /* pork-store crates */
        txt_lm = 1; sign_text(0, 4.1f, -0.42f, 0.098f, "SATRIALE'S", 176, 36, 36); txt_lm = 0;
    } else if (decor == 2) {
        mb(-4.3f, 3.6f, -0.32f, 4.3f, 4.6f, -0.02f, r[0], r[1], r[2]);                    /* neon band in the roof colour */
        mb(-1.2f, 0, -0.24f, 1.2f, 2.7f, -0.02f, d[0], d[1], d[2]);                       /* lit doorway */
        mb(-3.8f, 3.65f, -0.36f, 3.8f, 4.55f, -0.3f, 24, 10, 20);                          /* dark backing for the neon letters */
        txt_lm = 1; sign_text(0, 3.72f, -0.43f, 0.125f, "BADA BING", 255, 80, 170); txt_lm = 0;
        for (int i = 0; i < 3; i++) mb(-4.0f + i * 2.8f, 0.8f, -0.12f, -3.5f + i * 2.8f, 3.4f, 0.02f, 236, 90, 220);
    } else if (decor == 3) {
        mb(-4.4f, 3.9f, -0.3f, 4.4f, 5.0f, -0.02f, r[0], r[1], r[2]);                    /* depot fascia */
        for (int i = 0; i < 3; i++) mb(-4.0f + i * 2.8f, 0, -0.9f, -2.8f + i * 2.8f, 1.4f, 1.6f, 44, 124, 66);  /* dumpsters */
        mb(2.2f, 0, -0.26f, 4.2f, 2.8f, -0.02f, 92, 92, 98);                              /* roller door */
        txt_lm = 1; sign_text(0, 4.0f, -0.37f, 0.14f, "BARONE", 30, 30, 44); txt_lm = 0;
    } else {
        mb(-4.4f, 0, -1.0f, -3.4f, 1.2f, 3.0f, 46, 132, 64);                            /* hedge by the house */
        mb(-4.2f, 5.6f, -0.2f, -0.4f, 7.0f, 1.6f, r[0], r[1], r[2]);                    /* gable in the roof colour */
    }
}
static void landmarks(int which)
{
    /* The follow camera sits 5.5 m behind the skater and the DS build only carries geometry out to roughly 10 m
     * from it, so a landmark parked at the far end of the plaza is never drawn at all. Stand it just off the
     * spawn instead - the shipped data puts it 4 m ahead and 7 m to the skater's left, facade square to the camera.
     * That puts it about 9 m from the follow camera, filling the left of the default riding view without standing
     * in the ride line. Both numbers come from the level's landmark data, so the park builder can move it.
     * (This is why the old side-wall copies only appeared when the skater turned to face a wall.) */
    const float AHEAD = LM_AHEAD[which & 3], SIDE = LM_SIDE[which & 3];   /* from the project's level data */
    float yaw = PK->yaw / DEG, fx = sinf(yaw), fz = cosf(yaw);
    float lx = cosf(yaw), lz = -sinf(yaw);                    /* the skater's left: the facade runs this way */
    lmx = PK->sx + fx * AHEAD + lx * SIDE;
    lmz = PK->sz + fz * AHEAD + lz * SIDE;
    if (fabsf(fz) >= fabsf(fx)) { lux = lx >= 0 ? 1 : -1; luz = 0; lvx = 0; lvz = fz >= 0 ? 1 : -1; }
    else { lux = 0; luz = lz >= 0 ? 1 : -1; lvx = fx >= 0 ? 1 : -1; lvz = 0; }
    /* The front of the building stands just past the arena's far wall. The level data put it 57 m ahead, which on the
     * 68 m campaign arenas is on top of the quarter pipe: its solid box sat across the ramp's top and lip, so riding up
     * the vert bounced the skater off an invisible wall. Behind the wall it rises over it and fills the end of the view. */
    if (lvz > 0 && lmz < AZ + 0.6f) lmz = AZ + 0.6f; if (lvz < 0 && lmz > -(AZ + 0.6f)) lmz = -(AZ + 0.6f);
    if (lvx > 0 && lmx < AX + 0.6f) lmx = AX + 0.6f; if (lvx < 0 && lmx > -(AX + 0.6f)) lmx = -(AX + 0.6f);
    landmark_body(which);
}

static int tSkyL = -1, tLandL = -1, tWallL = -1;
static u32 park_pool[70000];                  /* the park's display list lives here, not in the shared pool the body uses */
static void level_dress(int which);
/* ---- level extras drawn into the park list: wedge ramps, gap channels, and the whole mall ---- */
static void tree(float x, float z, float s);
/* scenery you cannot ride through: floor = 2 marks a prop (solid, drawn by its own code) */
static int g_prop_on;   /* props register only while the park is built (the cut-scene sets reuse the same scenery helpers) */
static void prop(float x0, float z0, float x1, float z1, float h) { if (g_prop_on && nXB < 64) XB[nXB++] = (XBox){ x0 < x1 ? x0 : x1, z0 < z1 ? z0 : z1, x0 < x1 ? x1 : x0, z0 < z1 ? z1 : z0, h, 2 }; }
static void wedge_draw(const XWedge *w, int r, int g, int b)
{
    float ha = w->ya, hb = w->yb, x0 = w->xa, x1 = w->xb, z0 = w->za, z1 = w->zb;
    #define WV(x, y, z) V((x), (y) + sbase(z), (z))
    BIND(0); BEGIN(GL_QUADS);
    C(r, g, b);
    if (w->axis) { WV(x0, ha, z0); WV(x0, ha, z1); WV(x1, hb, z1); WV(x1, hb, z0); } else { WV(x0, ha, z0); WV(x1, ha, z0); WV(x1, hb, z1); WV(x0, hb, z1); }
    C(r * 3 / 5, g * 3 / 5, b * 3 / 5);
    if (w->axis) { WV(x0, 0, z0); WV(x1, 0, z0); WV(x1, hb, z0); WV(x0, ha, z0); WV(x0, 0, z1); WV(x1, 0, z1); WV(x1, hb, z1); WV(x0, ha, z1); }
    else { WV(x0, 0, z0); WV(x0, 0, z1); WV(x0, hb, z1); WV(x0, ha, z0); WV(x1, 0, z0); WV(x1, 0, z1); WV(x1, hb, z1); WV(x1, ha, z0); }
    C(r * 2 / 3, g * 2 / 3, b * 2 / 3);
    if (w->axis) { if (hb > ha) { WV(x1, 0, z0); WV(x1, 0, z1); WV(x1, hb, z1); WV(x1, hb, z0); } else { WV(x0, 0, z0); WV(x0, 0, z1); WV(x0, ha, z1); WV(x0, ha, z0); } }
    else { if (hb > ha) { WV(x0, 0, z1); WV(x1, 0, z1); WV(x1, hb, z1); WV(x0, hb, z1); } else { WV(x0, 0, z0); WV(x1, 0, z0); WV(x1, ha, z0); WV(x0, ha, z0); } }
    END();
    #undef WV
}
/* ---- the mall: a long two-storey atrium concourse with glass storefronts on both floors on each side, open-to-below
 * balconies with railings, paired escalators and a food court with counter stalls and shared tables at the far end.
 * Layout follows a real regional mall: inward-facing inline shops along a ~28 m wide corridor, skylit centre, anchors /
 * food court at the end. Quads are used instead of boxes and lettering is kept to a few signs so the display list and
 * vertex budget stay close to the old 36 x 32 m mall. */
static void mqx(float x, float z0, float z1, float y0, float y1, int r, int g, int b)
{ C(r, g, b); V(x, y0, z0); V(x, y0, z1); V(x, y1, z1); V(x, y1, z0); }
static void mqz(float z, float x0, float x1, float y0, float y1, int r, int g, int b)
{ C(r, g, b); V(x0, y0, z); V(x1, y0, z); V(x1, y1, z); V(x0, y1, z); }
static void mqy(float y, float x0, float z0, float x1, float z1, int r, int g, int b)
{ C(r, g, b); V(x0, y, z0); V(x1, y, z0); V(x1, y, z1); V(x0, y, z1); }
/* lettering flat on a side wall (constant x): the concourse shops face across the corridor, not down it. */
static void mall_sign_x(float x, float y0, float zc, float cell, const char *s, int flip, int r, int g, int b)
{
    int n = strlen(s); float z = zc - (n * 6 - 1) * cell * 0.5f;
    BIND(0); BEGIN(GL_QUADS); C(r, g, b);
    for (int i = 0; s[i]; i++, z += 6 * cell) {
        const unsigned char *rw = 0;
        for (unsigned k = 0; k < sizeof GLY5 / sizeof GLY5[0]; k++) if (GLY5[k].c == s[i]) rw = GLY5[k].r;
        if (!rw) continue;
        for (int row = 0; row < 7; row++) {
            float y = y0 + (6 - row) * cell; int bit = 0;
            while (bit < 5) {
                if (!((rw[row] >> (4 - bit)) & 1)) { bit++; continue; }
                int e = bit; while (e < 5 && ((rw[row] >> (4 - e)) & 1)) e++;
                float za = z + bit * cell, zb = z + e * cell;
                if (flip) { float t = 2 * zc - za; za = 2 * zc - zb; zb = t; }
                V(x, y, za); V(x, y, zb); V(x, y + cell, zb); V(x, y + cell, za);
                bit = e;
            }
        }
    }
    END();
}
static void geo_mall(void)
{
    const float D = 3.2f, H = 9.2f;
    /* Shell: ceiling with skylights and ribs, walls above and behind the storefronts, food court walls and end wall. */
    BIND(0); BEGIN(GL_QUADS);
    mqy(H, -14.6f, -19.0f, 14.6f, 25.8f, 240, 236, 228);
    mqy(H, -25.5f, -31.8f, 25.5f, -19.0f, 240, 236, 228);
    mqy(H - 0.04f, -5.0f, -18.0f, 5.0f, 25.0f, 255, 255, 250);          /* long barrel skylight down the concourse */
    mqy(H - 0.04f, -15.0f, -30.0f, 15.0f, -20.0f, 255, 255, 250);      /* food court skylight */
    for (int i = 0; i < 9; i++) { float z = -17.0f + i * 5.0f; mqy(H - 0.05f, -5.0f, z - 0.12f, 5.0f, z + 0.12f, 190, 184, 172); }
    mqx(-14.6f, -19.0f, 25.8f, 5.9f, H, 224, 218, 206); mqx(14.6f, -19.0f, 25.8f, 5.9f, H, 224, 218, 206);
    mqx(-14.6f, -19.0f, 25.8f, 0, 5.9f, 208, 202, 188); mqx(14.6f, -19.0f, 25.8f, 0, 5.9f, 208, 202, 188);
    mqx(-25.5f, -31.8f, -19.0f, 0, H, 222, 216, 204); mqx(25.5f, -31.8f, -19.0f, 0, H, 222, 216, 204);
    mqz(-31.8f, -25.5f, 25.5f, 0, H, 224, 218, 206);
    mqz(-19.0f, -25.5f, -14.6f, 0, H, 220, 214, 202); mqz(-19.0f, 14.6f, 25.5f, 0, H, 220, 214, 202);
    mqz(25.8f, -14.6f, 14.6f, 0, H, 226, 220, 208);
    END();
    /* Polished tile accents on the mall floor: centre runner, balcony-line borders and the food court aisle. */
    BIND(0); BEGIN(GL_QUADS);
    mqy(0.016f, -2.8f, -19.0f, 2.8f, 25.5f, 198, 186, 160);
    mqy(0.016f, -8.75f, -19.0f, -8.55f, 25.8f, 150, 130, 102); mqy(0.016f, 8.55f, -19.0f, 8.75f, 25.8f, 150, 130, 102);
    mqy(0.016f, -3.0f, -30.0f, 3.0f, -20.0f, 190, 176, 150);
    END();
    /* Open balconies either side: deck, underside, warm fascia, accent strip, railing posts and the columns under them. */
    BIND(0); BEGIN(GL_QUADS);
    mqy(D, -14.6f, -19.0f, -8.6f, 25.8f, 200, 184, 156); mqy(D, 8.6f, -19.0f, 14.6f, 25.8f, 200, 184, 156);
    mqy(2.92f, -14.6f, -19.0f, -8.6f, 25.8f, 172, 162, 142); mqy(2.92f, 8.6f, -19.0f, 14.6f, 25.8f, 172, 162, 142);
    mqx(-8.6f, -19.0f, 25.8f, 2.92f, D, 126, 102, 72); mqx(8.6f, -19.0f, 25.8f, 2.92f, D, 126, 102, 72);
    mqz(-19.0f, -14.6f, -8.6f, 2.92f, D, 126, 102, 72); mqz(-19.0f, 8.6f, 14.6f, 2.92f, D, 126, 102, 72);
    mqy(D + 0.006f, -11.85f, -18.6f, -11.45f, 25.4f, 160, 140, 108); mqy(D + 0.006f, 11.45f, -18.6f, 11.85f, 25.4f, 160, 140, 108);
    for (int s = -1; s <= 1; s += 2) {
        for (int i = 0; i <= 12; i++) { float z = -18.5f + i * 3.5f; mqx(s * 8.6f, z - 0.06f, z + 0.06f, D, D + 0.92f, 96, 100, 116); }
        float ex = s * 11.6f;
        mqz(-19.0f, ex - 0.06f, ex + 0.06f, D, D + 0.92f, 96, 100, 116);
    }
    for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 2; k++) {
        float px = s * 8.9f, pz = k ? 7.0f : -11.0f;
        mqx(px - 0.28f, pz - 0.28f, pz + 0.28f, 0, 2.92f, 198, 190, 174); mqx(px + 0.28f, pz - 0.28f, pz + 0.28f, 0, 2.92f, 186, 178, 162);
        mqz(pz - 0.28f, px - 0.28f, px + 0.28f, 0, 2.92f, 190, 182, 166); mqz(pz + 0.28f, px - 0.28f, px + 0.28f, 0, 2.92f, 178, 170, 154);
    }
    END();
    box(-8.70f, D + 0.90f, -19.0f, -8.50f, D + 1.00f, 25.8f, 176, 182, 198);   /* balcony handrails */
    box(8.50f, D + 0.90f, -19.0f, 8.70f, D + 1.00f, 25.8f, 176, 182, 198);
    box(-14.5f, D + 0.90f, -19.1f, -8.6f, D + 1.00f, -18.9f, 176, 182, 198);
    box(8.6f, D + 0.90f, -19.1f, 14.5f, D + 1.00f, -18.9f, 176, 182, 198);
    /* Storefronts: eight bays on each side on the ground floor and eight on the upper balcony, each a door/display window and a coloured sign band. */
    static const u8 SHC[8][3] = { {196,54,54},{214,146,42},{46,92,168},{160,66,150},{62,132,70},{188,96,42},{42,140,150},{118,72,168} };
    BIND(0); BEGIN(GL_QUADS);
    for (int s = -1; s <= 1; s += 2) {
        float xb = s * 14.54f, xw = s * 14.50f;   /* WP-7.163: sign band 6 cm off the wall, window 4 cm off the band */
        for (int i = 0; i < 8; i++) {
            float z0 = -19.0f + i * 5.6f, z1 = z0 + 5.6f;
            const u8 *sc = SHC[(i + (s > 0 ? 3 : 0)) % 8];
            mqx(xw, z0 + 0.35f, z1 - 0.35f, 3.65f, 5.05f, 208, 224, 240);                         /* upper shop window */
            mqx(xb, z0 + 0.25f, z1 - 0.25f, 5.15f, 5.75f, sc[0], sc[1], sc[2]);                 /* upper sign band */
            mqx(xw, z0 + 0.30f, z0 + 1.20f, 0, 2.05f, 38, 44, 58);                              /* shop door */
            mqx(xw, z0 + 1.35f, z1 - 0.35f, 0.45f, 2.05f, 214, 228, 242);                       /* display window */
            mqx(xw - s * 0.05f, z0 + 1.35f, z1 - 0.35f, 0.45f, 0.75f, sc[0] * 3 / 4, sc[1] * 3 / 4, sc[2] * 3 / 4);
            mqx(xb, z0 + 0.25f, z1 - 0.25f, 2.12f, 2.78f, sc[0], sc[1], sc[2]);                 /* ground sign band */
        }
    }
    END();
    /* A few shop names on the side walls: enough to read as stores without blowing the polygon budget. */
    mall_sign_x(-14.40f, 2.18f, -10.6f, 0.08f, "BOOKS", 1, 255, 246, 220);
    mall_sign_x(-14.40f, 2.18f, 6.2f, 0.08f, "CAFE", 1, 255, 246, 220);
    mall_sign_x(14.40f, 2.18f, -5.0f, 0.08f, "TOYS", 0, 255, 246, 220);
    mall_sign_x(14.40f, 2.18f, 17.4f, 0.08f, "PIZZA", 0, 255, 246, 220);
    /* Food court: six counter stalls along the back wall, each with a dark serving hatch, front counter, menu board and coloured sign. */
    BIND(0); BEGIN(GL_QUADS);
    static const u8 FC[6][3] = { {196,58,48},{222,142,44},{232,198,74},{72,122,82},{166,72,148},{58,120,168} };
    for (int i = 0; i < 6; i++) {
        float x0 = -22.15f + i * 7.5f, x1 = x0 + 6.8f, zc = -31.55f;
        mqz(zc, x0, x1, 0, 1.05f, FC[i][0] * 3 / 5, FC[i][1] * 3 / 5, FC[i][2] * 3 / 5);
        mqz(zc + 0.02f, x0 - 0.1f, x1 + 0.1f, 1.05f, 1.15f, 250, 240, 216);
        mqz(zc + 0.04f, x0 + 0.3f, x1 - 0.3f, 1.15f, 2.45f, 26, 22, 28);
        mqz(zc + 0.08f, x0 + 1.7f, x1 - 1.7f, 1.55f, 2.25f, 255, 248, 220);
        mqz(zc + 0.10f, x0 + 2.0f, x1 - 2.0f, 1.82f, 1.98f, 90, 60, 44);
        mqz(zc + 0.10f, x0 - 0.1f, x1 + 0.1f, 2.55f, 3.25f, FC[i][0], FC[i][1], FC[i][2]);
    }
    END();
    box(-14.6f, 5.85f, -19.25f, 14.6f, 6.9f, -19.05f, 42, 54, 104);     /* portal beam into the food court */
    txt_lm = 0; txt_mir = 0; sign_text(0, 6.03f, -18.95f, 0.10f, "FOOD COURT", 255, 226, 140);
    /* Entrance doors and THE MALL lettering on the wall behind the spawn. */
    box(-3.5f, 0, 25.72f, 3.5f, 3.6f, 25.79f, 46, 52, 68);
    box(-3.1f, 0.1f, 25.68f, -0.1f, 3.25f, 25.73f, 176, 214, 236); box(0.1f, 0.1f, 25.68f, 3.1f, 3.25f, 25.73f, 176, 214, 236);
    box(-3.7f, 3.6f, 25.65f, 3.7f, 4.25f, 25.78f, 60, 72, 116);
    txt_mir = 1; sign_text(0, 4.55f, 25.62f, 0.18f, "THE MALL", 32, 46, 118); txt_mir = 0;
    /* Food court shared tables with two long benches each, plus planters along the concourse. */
    static const float TX[4] = { -13.0f, -4.8f, 4.8f, 13.0f }, TZ[4] = { -25.2f, -27.4f, -27.4f, -25.2f };
    for (int i = 0; i < 4; i++) {
        float tx = TX[i], tz = TZ[i];
        box(tx - 0.85f, 0.70f, tz - 0.85f, tx + 0.85f, 0.82f, tz + 0.85f, 234, 226, 208);
        box(tx - 0.16f, 0, tz - 0.16f, tx + 0.16f, 0.70f, tz + 0.16f, 96, 86, 74);
        box(tx - 0.85f, 0, tz - 1.32f, tx + 0.85f, 0.42f, tz - 1.05f, 176, 120, 72);
        box(tx - 0.85f, 0, tz + 1.05f, tx + 0.85f, 0.42f, tz + 1.32f, 176, 120, 72);
        prop(tx - 0.9f, tz - 1.36f, tx + 0.9f, tz + 1.36f, 0.80f);
    }
    for (int s = -1; s <= 1; s += 2) {
        float px = s * 13.4f, pz = 4.0f;
        box(px - 0.7f, 0, pz - 0.7f, px + 0.7f, 0.62f, pz + 0.7f, 150, 146, 136);
        box(px - 0.5f, 0.62f, pz - 0.5f, px + 0.5f, 1.45f, pz + 0.5f, 62, 132, 72);
        prop(px - 0.72f, pz - 0.72f, px + 0.72f, pz + 0.72f, 1.0f);
    }
    /* Centre-court fountain (same place and FOUNTAIN JUMP gap as before). */
    box(-2.5f, 0, -3.5f, 2.5f, 0.58f, -3.25f, 232, 228, 216); box(-2.5f, 0, 1.25f, 2.5f, 0.58f, 1.5f, 232, 228, 216);
    box(-2.5f, 0, -3.5f, -2.25f, 0.58f, 1.5f, 232, 228, 216); box(2.25f, 0, -3.5f, 2.5f, 0.58f, 1.5f, 232, 228, 216);
    BIND(0); BEGIN(GL_QUADS); C(70, 150, 214); V(-2.25f, 0.46f, -3.25f); V(2.25f, 0.46f, -3.25f); V(2.25f, 0.46f, 1.25f); V(-2.25f, 0.46f, 1.25f); END();
    box(-0.5f, 0.4f, -1.5f, 0.5f, 1.15f, -0.5f, 214, 210, 198); box(-1.1f, 1.15f, -2.1f, 1.1f, 1.3f, 0.1f, 224, 220, 208); box(-0.12f, 1.3f, -1.12f, 0.12f, 2.0f, -0.88f, 196, 206, 220);
    for (int i = 0; i < nXW; i++) if (XW[i].esc) wedge_draw(&XW[i], 138, 142, 152);                    /* escalators */
}
static void draw_extras(void)
{
    for (int i = 0; i < nXG; i++) if (XG[i].pit && !is_cinema) {                                       /* the gap: water or a dark chasm, with a hazard edge (the cinema audience is drawn by geo_cinema) */
        const XGap *g = &XG[i]; int vert = g->pts >= 2000;
        box(g->x0, 0, g->z0, g->x1, 0.04f, g->z1, vert ? 14 : 40, vert ? 10 : 110, vert ? 24 : 190);
        box(g->x0 - 0.12f, 0, g->z0, g->x0, 0.07f, g->z1, 240, 200, 30); box(g->x1, 0, g->z0, g->x1 + 0.12f, 0.07f, g->z1, 240, 200, 30);
        box(g->x0, 0, g->z0 - 0.12f, g->x1, 0.07f, g->z0, 240, 200, 30); box(g->x0, 0, g->z1, g->x1, 0.07f, g->z1 + 0.12f, 240, 200, 30);
    }
    for (int i = 0; i < nXW; i++) if (!XW[i].esc) wedge_draw(&XW[i], XW[i].lv >= 25 ? 150 : 190, XW[i].lv >= 25 ? 154 : 150, XW[i].lv >= 25 ? 168 : 96);
}

/* ---- WP-7.150 unlockable levels: built in code like the mall (the park blob carries colours, spawn, letters, goals) ---- */
/* Mountain Trail's eight grind lines: five fallen logs (kind 0) and three guardrails (kind 1), heights relative to the slope */
static const Rail MRAIL[8] = {
    { -14.0f, -18.0f, -6.0f, -17.4f, 0.35f, 0 }, { 6.0f, -12.0f, 14.0f, -12.6f, 0.35f, 0 }, { -16.0f, -2.0f, -8.0f, -2.8f, 0.35f, 0 },
    { 9.0f, 4.0f, 17.0f, 4.8f, 0.35f, 0 }, { -13.0f, 10.0f, -5.0f, 10.6f, 0.35f, 0 },
    { 10.0f, -20.0f, 10.0f, -10.0f, 0.75f, 1 }, { -17.0f, -8.0f, -17.0f, 2.0f, 0.75f, 1 }, { 8.0f, 10.0f, 8.0f, 19.0f, 0.75f, 1 }
};
static float bowl_h(float x, float z)
{
    float bx = (x + 10.0f) / 8.0f, bz = (z - 2.0f) / 6.0f, q = bx * bx + bz * bz;
    return q >= 1.0f ? 0.8f : 0.8f * q;
}
static void geo_prison(void)
{
    const float W = AX + 0.4f, D2 = AZ + 0.4f;
    BIND(0); BEGIN(GL_QUADS);
    mqy(0.0f, -W, -D2, W, D2, 150, 148, 142);                                             /* concrete yard */
    mqy(0.012f, -32.0f, -20.0f, 32.0f, 20.0f, 134, 132, 128);
    mqy(0.02f, -28.0f, -16.0f, 28.0f, -15.8f, 226, 222, 208); mqy(0.02f, -28.0f, 15.8f, 28.0f, 16.0f, 226, 222, 208);
    mqy(0.02f, -28.0f, -16.0f, -27.8f, 16.0f, 226, 222, 208); mqy(0.02f, 27.8f, -16.0f, 28.0f, 16.0f, 226, 222, 208);
    mqy(0.02f, -0.1f, -16.0f, 0.1f, 16.0f, 226, 222, 208);
    END();
    /* perimeter wall with razor wire, cell block behind the far wall, four guard towers on the corners */
    box(-W, 0, -D2, W, 4.6f, -D2 + 0.4f, 118, 114, 108); box(-W, 0, D2 - 0.4f, W, 4.6f, D2, 118, 114, 108);
    box(-W, 0, -D2, -W + 0.4f, 4.6f, D2, 118, 114, 108); box(W - 0.4f, 0, -D2, W, 4.6f, D2, 118, 114, 108);
    box(-W, 4.6f, -D2, W, 4.75f, -D2 + 0.12f, 56, 56, 60); box(-W, 4.6f, D2 - 0.12f, W, 4.75f, D2, 56, 56, 60);
    box(-W, 4.6f, -D2, -W + 0.12f, 4.75f, D2, 56, 56, 60); box(W - 0.12f, 4.6f, -D2, W, 4.75f, D2, 56, 56, 60);
    box(-28, 0, -D2 - 2.2f, 28, 9.0f, -D2 - 0.4f, 96, 92, 86);
    for (int i = 0; i < 8; i++) { box(-24.0f + i * 6.4f, 2.2f, -D2 - 0.42f, -22.8f + i * 6.4f, 3.3f, -D2 - 0.38f, 30, 30, 34); box(-24.0f + i * 6.4f, 5.4f, -D2 - 0.42f, -22.8f + i * 6.4f, 6.5f, -D2 - 0.38f, 30, 30, 34); }
    static const float TW[4][2] = { { -31, -27 }, { 31, -27 }, { -31, 27 }, { 31, 27 } };
    for (int i = 0; i < 4; i++) {
        float tx = TW[i][0], tz = TW[i][1];
        box(tx - 1.1f, 0, tz - 1.1f, tx + 1.1f, 5.6f, tz + 1.1f, 108, 104, 98);
        box(tx - 1.35f, 5.6f, tz - 1.35f, tx + 1.35f, 5.85f, tz + 1.35f, 70, 70, 76);
        box(tx - 0.9f, 6.0f, tz - 0.9f, tx + 0.9f, 6.5f, tz + 0.9f, 196, 186, 148);
        box(tx - 0.10f, 5.85f, tz - 3.2f, tx + 0.10f, 6.02f, tz + 3.2f, 32, 32, 36);   /* the sniper's rifle, pointing into the yard */
    }
    /* raised concrete deck around the drained pool */
    static const float DK[4][4] = { { -22, -8, -18, 12 }, { -2, -8, 2, 12 }, { -18, -8, -2, -4 }, { -18, 8, -2, 12 } };
    for (int i = 0; i < 4; i++) { box(DK[i][0], 0, DK[i][1], DK[i][2], 0.8f, DK[i][3], 186, 182, 172); box(DK[i][0], 0.8f, DK[i][1], DK[i][2], 0.83f, DK[i][3], 204, 200, 190); }
    /* the drained bowl: 0.8 * ((x+10)/8)^2 + ((z-2)/6)^2, same curve surf() rides */
    BIND(0); BEGIN(GL_QUADS);
    for (int ix = 0; ix < 8; ix++) for (int iz = 0; iz < 6; iz++) {
        float x0 = -18.0f + ix * 2.0f, x1 = x0 + 2.0f, z0 = -4.0f + iz * 2.0f, z1 = z0 + 2.0f;
        float ha = bowl_h(x0, z0), hb = bowl_h(x1, z0), hc = bowl_h(x1, z1), hd = bowl_h(x0, z1), dm = (ha + hb + hc + hd) * 0.25f;
        int g = 146 + (int)(dm * 80);
        C(g - 12, g, g + 2); V(x0, ha, z0); V(x1, hb, z0); V(x1, hc, z1); V(x0, hd, z1);
    }
    END();
    box(-18.0f, 0.72f, -4.05f, -2.0f, 0.86f, -3.95f, 124, 172, 190); box(-18.0f, 0.72f, 7.95f, -2.0f, 0.86f, 8.05f, 124, 172, 190);   /* painted pool rim */
    box(-18.05f, 0.72f, -4.0f, -17.95f, 0.86f, 8.0f, 124, 172, 190); box(-2.05f, 0.72f, -4.0f, -1.95f, 0.86f, 8.0f, 124, 172, 190);
    /* the four coping bars the load_park rails ride along */
    box(-18.05f, 0.81f, -4.05f, -1.95f, 0.91f, -3.95f, 214, 218, 232); box(-18.05f, 0.81f, 7.95f, -1.95f, 0.91f, 8.05f, 214, 218, 232);
    box(-18.05f, 0.81f, -4.05f, -17.95f, 0.91f, 8.05f, 214, 218, 232); box(-1.95f, 0.81f, -4.05f, -2.05f, 0.91f, 8.05f, 214, 218, 232);
    box(-17.9f, 0.0f, -3.9f, -17.75f, 0.82f, 1.0f, 170, 174, 186); box(-17.9f, 0.0f, 0.9f, -17.75f, 1.4f, 1.05f, 170, 174, 186);   /* ladder */
    /* weight bench under the WEIGHT BENCH GAP */
    box(10.5f, 0, -0.6f, 15.5f, 0.5f, 0.6f, 56, 56, 66); box(10.6f, 0.5f, -0.42f, 15.4f, 0.62f, 0.42f, 130, 40, 46);
    box(10.9f, 0, -0.5f, 11.1f, 0.5f, 0.5f, 40, 40, 48); box(14.9f, 0, -0.5f, 15.1f, 0.5f, 0.5f, 40, 40, 48);
    for (int i = 0; i < 3; i++) box(15.8f + i * 0.5f, 0, -1.6f - i * 0.2f, 16.3f + i * 0.5f, 0.34f, -1.5f - i * 0.2f, 90, 90, 98);   /* dumbbell rack */
    box(-21.6f, 0.0f, -6.8f, -18.4f, 3.6f, -6.4f, 70, 66, 62); box(-21.2f, 0.0f, -6.8f, -18.8f, 3.2f, -6.48f, 44, 44, 52);          /* guard shack by the deck */
    txt_mir = 0; txt_lm = 0; sign_text(0, 3.0f, -D2 + 0.52f, 0.22f, "STATE PEN", 222, 202, 120);
}
static void geo_mountain(void)
{
    BIND(0); BEGIN(GL_QUADS);
    for (int iz = 0; iz < 17; iz++) for (int ix = 0; ix < 8; ix++) {                     /* snow slope */
        float z0 = -AZ + iz * (2.0f * AZ / 17.0f), z1 = z0 + (2.0f * AZ / 17.0f), x0 = -AX + ix * (2.0f * AX / 8.0f), x1 = x0 + (2.0f * AX / 8.0f);
        int t = ((ix * 3 + iz * 5) & 3) * 5;
        C(230 + t / 2, 236 + t / 2, 246); V(x0, sbase(z0), z0); V(x1, sbase(z0), z0); V(x1, sbase(z1) + (t ? 0.012f : 0.0f), z1); V(x0, sbase(z1) + (t ? 0.012f : 0.0f), z1);
    }
    C(212, 220, 234);                                                                     /* packed trail down the middle */
    for (int iz = 0; iz < 17; iz++) { float z0 = -AZ + iz * (2.0f * AZ / 17.0f), z1 = z0 + (2.0f * AZ / 17.0f); V(-8, sbase(z0) + 0.03f, z0); V(8, sbase(z0) + 0.03f, z0); V(8, sbase(z1) + 0.03f, z1); V(-8, sbase(z1) + 0.03f, z1); }
    for (int i = 0; i < 3; i++) {                                                         /* poison ivy patches: leafy green with purple flowers */
        float x0 = IVY[i][0], z0 = IVY[i][1], x1 = IVY[i][2], z1 = IVY[i][3];
        for (int q = 0; q < 8; q++) {
            float fx = x0 + ((q * 37) % 100) / 100.0f * (x1 - x0), fz = z0 + ((q * 61 + 13) % 100) / 100.0f * (z1 - z0), y = sbase(fz) + 0.06f + (q & 1) * 0.10f, r = 0.42f;
            C(q & 1 ? 46 : 58, q & 1 ? 118 : 142, q & 1 ? 40 : 52); V(fx - r, y, fz); V(fx, y + 0.05f, fz - r); V(fx + r, y, fz); V(fx, y + 0.05f, fz + r);
            C(118, 72, 126); V(fx - 0.13f, y + 0.06f, fz); V(fx, y + 0.16f, fz - 0.13f); V(fx + 0.13f, y + 0.06f, fz); V(fx, y + 0.16f, fz + 0.13f);
        }
    }
    END();
    for (int i = 0; i < 8; i++) {                                                         /* pines along both edges of the trail */
        float z = -28.0f + i * 7.6f, b = sbase(z);
        for (int s = -1; s <= 1; s += 2) {
            float x = s * (AX - 2.8f - (i & 1) * 1.6f);
            box(x - 0.22f, b, z - 0.22f, x + 0.22f, b + 2.0f, z + 0.22f, 86, 62, 42);
            box(x - 1.25f, b + 1.8f, z - 1.25f, x + 1.25f, b + 4.2f, z + 1.25f, 46, 98, 62);
            box(x - 0.75f, b + 4.2f, z - 0.75f, x + 0.75f, b + 5.4f, z + 0.75f, 62, 120, 78);
        }
    }
    for (int i = 0; i < 8; i++) {                                                         /* the grind lines: logs and guardrails */
        const Rail *r = &MRAIL[i]; float b = sbase((r->z0 + r->z1) * 0.5f);
        float xa = r->x0 < r->x1 ? r->x0 : r->x1, xb = r->x0 < r->x1 ? r->x1 : r->x0, za = r->z0 < r->z1 ? r->z0 : r->z1, zb = r->z0 < r->z1 ? r->z1 : r->z0;
        if (r->kind == 0) { box(xa - 0.2f, b + r->h - 0.22f, za - 0.2f, xb + 0.2f, b + r->h + 0.24f, zb + 0.2f, 94, 64, 40); box(xa - 0.12f, b + r->h - 0.16f, za - 0.12f, xb + 0.12f, b + r->h + 0.18f, zb + 0.12f, 124, 86, 54); }
        else { box(xa - 0.08f, b + r->h - 0.08f, za - 0.08f, xb + 0.08f, b + r->h + 0.10f, zb + 0.08f, 178, 182, 194);
            box(xa - 0.07f, b, za - 0.07f, xa + 0.07f, b + r->h, za + 0.07f, 70, 74, 84); box(xb - 0.07f, b, zb - 0.07f, xb + 0.07f, b + r->h, zb + 0.07f, 70, 74, 84); }
    }
    /* chalet at the top, a sign and a snow marker */
    { float b = sbase(-31.5f); box(-7.0f, b, -33.6f, 7.0f, b + 3.4f, -31.2f, 128, 86, 56); box(-7.6f, b + 3.4f, -33.9f, 7.6f, b + 3.9f, -30.8f, 236, 240, 246); box(-1.0f, b, -31.25f, 1.0f, b + 2.2f, -31.15f, 70, 46, 30); }
}
static void cine_person(float x, float z, float y, int c)
{
    box(x - 0.24f, y, z - 0.18f, x + 0.24f, y + 0.52f, z + 0.18f, c, c + 10, c + 22);
    box(x - 0.13f, y + 0.52f, z - 0.13f, x + 0.13f, y + 0.80f, z + 0.13f, 30 + (c % 6), 22 + (c % 4), 18);
}
static void geo_cinema(void)
{
    const float H = 8.0f;
    BIND(0); BEGIN(GL_QUADS);
    mqy(0.02f, -AX, -AZ, AX, AZ, 84, 18, 28);                                             /* red carpet */
    mqy(0.03f, -2.6f, 0.0f, 2.6f, 24.0f, 150, 34, 48);
    mqy(H, -AX, -AZ, AX, AZ, 22, 14, 22);                                                /* ceiling */
    for (int i = 0; i < 7; i++) mqy(H - 0.03f, -1.6f, -26.0f + i * 8.0f, 1.6f, -25.2f + i * 8.0f, 255, 236, 190);
    mqz(-AZ, -AX, AX, 0, H, 30, 20, 28); mqz(AZ, -AX, AX, 0, H, 40, 24, 32);
    mqx(-AX, -AZ, AZ, 0, H, 34, 22, 30); mqx(AX, -AZ, AZ, 0, H, 34, 22, 30);
    mqz(-AZ + 0.06f, -17.0f, 17.0f, 0.6f, 6.6f, 60, 40, 30);                             /* the screen */
    mqz(-AZ + 0.10f, -16.2f, 16.2f, 0.9f, 6.3f, 232, 224, 198);
    for (int i = 0; i < 12; i++) { mqz(-AZ + 0.14f, -17.6f + i * 0.55f, -17.1f + i * 0.55f, 0, 7.2f, 120, 14, 30); mqz(-AZ + 0.14f, 17.1f + i * 0.55f, 17.6f + i * 0.55f, 0, 7.2f, 120, 14, 30); }
    mqy(0.05f, -17.5f, -AZ + 0.2f, 17.5f, -AZ + 2.6f, 120, 30, 44);                      /* stage apron under the screen */
    mqy(0.04f, -3.4f, -7.5f, -2.6f, 30.0f, 170, 44, 58); mqy(0.04f, 2.6f, -7.5f, 3.4f, 30.0f, 170, 44, 58);   /* aisle carpets round the audience pit */
    END();
    txt_mir = 0; txt_lm = 0; sign_text(0, 7.0f, -AZ + 0.2f, 0.15f, "CHRIS'S DEBUT", 255, 224, 130);
    /* benches (the five XBoxes) and the seats with people in them */
    static const float SB[5][4] = { { -26, 3, -9, 5 }, { 9, 3, 26, 5 }, { -26, 8, -9, 10 }, { 9, 8, 26, 10 }, { -26, -26, 26, -24 } };
    for (int i = 0; i < 5; i++) { box(SB[i][0], 0, SB[i][1], SB[i][2], 0.55f, SB[i][3], 86, 30, 40); box(SB[i][0], 0.55f, SB[i][1], SB[i][2], 0.62f, SB[i][3], 140, 34, 48); }
    /* the audience in the pit the MOVIE DEBUT GAP jumps over: two rows of four */
    for (int r = 0; r < 2; r++) for (int i = 0; i < 4; i++) cine_person(-4.2f + i * 2.8f, -12.2f + r * 3.8f, 0.02f, 70 + ((i * 3 + r * 5) % 5) * 24);
    /* people in the side seats and one row near the screen */
    for (int i = 0; i < 3; i++) { cine_person(-21.0f + i * 4.4f, 4.0f, 0.62f, 60 + i * 22); cine_person(11.4f + i * 4.4f, 4.0f, 0.62f, 80 + i * 18); cine_person(-20.0f + i * 6.0f, 9.0f, 0.62f, 70 + i * 28); cine_person(11.0f + i * 6.0f, 9.0f, 0.62f, 66 + i * 24); }
    /* projector booth at the back of the hall, film beam and reel stacks */
    box(-3.0f, 5.0f, 21.0f, 3.0f, 7.0f, 25.5f, 44, 34, 44); box(-0.6f, 5.4f, 20.6f, 0.6f, 6.2f, 21.0f, 220, 210, 180);
    box(-2.4f, 0, 22.0f, -1.2f, 2.2f, 23.2f, 40, 40, 48); box(-1.4f, 2.2f, 22.2f, -0.6f, 3.0f, 23.0f, 180, 180, 190);
    box(1.4f, 0, 22.4f, 2.6f, 1.6f, 23.6f, 40, 40, 48);
    sign_text(0, 2.6f, AZ - 0.1f, 0.22f, "MOVIE THEATER", 240, 220, 150);
}
static void geo_leather(void)
{
    const float H = 7.5f;
    BIND(0); BEGIN(GL_QUADS);
    mqy(0.02f, -AX, -AZ, AX, AZ, 26, 14, 30);                                            /* dark floor */
    mqy(H, -AX, -AZ, AX, AZ, 18, 10, 22);
    mqz(-AZ, -AX, AX, 0, H, 32, 16, 36); mqz(AZ, -AX, AX, 0, H, 40, 20, 42);
    mqx(-AX, -AZ, AZ, 0, H, 34, 18, 38); mqx(AX, -AZ, AZ, 0, H, 30, 14, 34);
    static const u8 DC[6][3] = { {220,50,120},{60,190,230},{240,190,50},{140,70,220},{60,210,110},{240,100,50} };
    for (int ix = 0; ix < 8; ix++) for (int iz = 0; iz < 8; iz++) {                    /* lit dance-floor tiles */
        const u8 *dc = DC[(ix * 3 + iz * 5) % 6];
        mqy(0.03f, -8.0f + ix * 2.0f + 0.06f, -8.0f + iz * 2.0f + 0.06f, -8.0f + ix * 2.0f + 1.94f, -8.0f + iz * 2.0f + 1.94f, dc[0] * 2 / 3, dc[1] * 2 / 3, dc[2] * 2 / 3);
    }
    mqz(-AZ + 0.06f, -AX + 1.0f, AX - 1.0f, 5.4f, 5.52f, 240, 60, 160); mqz(AZ - 0.06f, -AX + 1.0f, AX - 1.0f, 5.4f, 5.52f, 80, 200, 250);
    mqx(-AX + 0.06f, -AZ + 1.0f, AZ - 1.0f, 5.4f, 5.52f, 240, 180, 60); mqx(AX - 0.06f, -AZ + 1.0f, AZ - 1.0f, 5.4f, 5.52f, 240, 60, 160);
    END();
    /* the bar: counter, top shelf, bottles, stools and the bar-top rail */
    box(-26.0f, 0, -12.0f, -22.0f, 1.05f, 12.0f, 60, 30, 40); box(-26.1f, 1.05f, -12.1f, -21.9f, 1.12f, 12.1f, 200, 150, 90);
    box(-26.4f, 0, -13.0f, -25.8f, 3.0f, 13.0f, 40, 20, 30);
    for (int i = 0; i < 4; i++) box(-26.2f, 1.4f + i * 0.45f, -12.0f, -25.9f, 1.48f + i * 0.45f, 12.0f, 120, 90, 60);
    for (int i = 0; i < 12; i++) { float z = -10.2f + i * 1.8f; box(-26.0f, 1.52f + (i & 1) * 0.45f, z - 0.12f, -25.75f, 1.95f + (i & 1) * 0.45f, z + 0.12f, 60 + (i * 37) % 140, 140 + (i * 53) % 100, 80 + (i * 29) % 120); }
    for (int i = 0; i < 6; i++) { float z = -10.0f + i * 4.0f; box(-21.2f, 0, z - 0.28f, -20.6f, 0.72f, z + 0.28f, 150, 40, 60); box(-21.35f, 0.72f, z - 0.32f, -20.45f, 0.80f, z + 0.32f, 220, 170, 110); }
    box(-24.05f, 1.10f, -12.0f, -23.95f, 1.20f, 12.0f, 214, 218, 232);
    for (int i = 0; i < 5; i++) box(-24.04f, 1.05f, -11.0f + i * 5.4f, -23.96f, 1.10f, -10.9f + i * 5.4f, 70, 74, 84);
    /* the stage: raised deck at x 16..30, z 0..14 with a neon lip, curtain backdrop and grind rails */
    box(16.0f, 0, 0.0f, 30.0f, 0.6f, 14.0f, 54, 26, 44);
    box(16.0f, 0.54f, -0.05f, 30.0f, 0.62f, 0.0f, 255, 60, 170); box(15.95f, 0.0f, 0.0f, 16.02f, 0.6f, 14.0f, 255, 60, 170);
    box(14.8f, 0, 14.0f, 30.4f, 5.2f, 14.5f, 34, 16, 30);
    BIND(0); BEGIN(GL_QUADS);
    for (int i = 0; i < 10; i++) mqz(13.96f, 15.6f + i * 1.46f, 16.9f + i * 1.46f, 0.6f, 4.6f, (i & 1) ? 128 : 96, 16, (i & 1) ? 44 : 32);
    END();
    txt_mir = 1; txt_lm = 0; sign_text(22.6f, 2.9f, 13.90f, 0.14f, "LEATHER AND LACE", 255, 120, 180); txt_mir = 0;
    box(16.0f, 1.15f, -0.05f, 30.0f, 1.25f, 0.05f, 214, 218, 232); box(15.95f, 1.15f, 0.0f, 16.05f, 1.25f, 14.0f, 214, 218, 232); box(29.95f, 1.15f, 0.0f, 30.05f, 1.25f, 14.0f, 214, 218, 232);
    for (int i = 0; i < 5; i++) { box(16.0f + i * 3.4f, 0.6f, -0.04f, 16.08f + i * 3.4f, 1.15f, 0.04f, 70, 74, 84); box(15.96f, 0.6f, 0.6f + i * 2.8f, 16.04f, 1.15f, 0.68f + i * 2.8f, 70, 74, 84); box(29.96f, 0.6f, 0.6f + i * 2.8f, 30.04f, 1.15f, 0.68f + i * 2.8f, 70, 74, 84); }
    sign_text(0, 2.5f, AZ - 0.1f, 0.22f, "LEATHER AND LACE", 255, 140, 190);
}

/* ---- prerendered ramp surface: skatelite / plywood panels with seams, screws, grain and tyre-scuff wear. Painted once at boot, 64x64, 8-bit paletted. */
static int tRamp = -1;
static u32 rh(u32 x) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return x * 2654435761u; }
static int make_ramp_tex(void)
{
    static u16 px[64 * 64];
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) {
        int panel = y >> 4, py = y & 15;
        int base = 188 + ((panel * 29) & 15) - 8;                                  /* each panel is a slightly different board */
        int grain = (int)((rh(x * 3 + panel * 977) >> 29) & 3) * 3 + (((x + panel * 11) >> 2) & 1) * 4;   /* long wood grain streaks across the panel */
        int r = base - grain, g = base * 0.80f - grain, b = base * 0.52f - grain;
        if (py == 0) { r = base * 0.45f; g = base * 0.36f; b = base * 0.24f; }                         /* dark seam between panels */
        else if (py == 1) { r += 14; g += 12; b += 8; }                                                   /* lit edge under the seam */
        if ((py == 3 || py == 12) && ((x & 15) == 4 || (x & 15) == 12)) { r = g = b = 70; }           /* screw heads */
        if ((rh(x * 131 + y * 17) & 255) < 5) { r -= 24; g -= 24; b -= 20; }                              /* chips and scuffs */
        if (((x + y * 3) % 29) < 2 && (rh(y) & 3) == 0) { r -= 26; g -= 22; b -= 18; }                  /* wheel marks */
        if (r < 0) r = 0; if (g < 0) g = 0; if (b < 0) b = 0; if (r > 255) r = 255; if (g > 255) g = 255; if (b > 255) b = 255;
        px[y * 64 + x] = RGB15(r >> 3, g >> 3, b >> 3) | BIT(15);
    }
    return load_tex_pal(px, 64, 64, 1);
}
static void build_park(void)
{
    g_prop_on = 1;
    rec_pool(park_pool);
    const Park *K = PK; float qh = K->qh;
    if (tSkyL < 0) {   // the shared asset library: skyline backdrop + land type (loaded once, before the display list starts)
        const unsigned char *aS = aset_tex(nr_gamedata, ASET_SKY), *aL = aset_tex(nr_gamedata, ASET_LAND), *aW = aset_tex(nr_gamedata, ASET_WALL);
        tSkyL = aS ? load_tex(aS, 128, 64, 1) : 0; tLandL = aL ? load_tex(aL, 64, 64, 1) : 0; tWallL = aW ? load_tex(aW, 64, 64, 1) : 0;
    }
    if (tRamp < 0) tRamp = make_ramp_tex();
    int tS = tSkyL, tL = tLandL;
    if (is_room || is_mountain) tS = 0;      /* the mountain trail uses the park's own sky gradient, not the city skyline texture */
    if (is_new) tL = 0;
    load_landmarks();
    lm_which = CAMP_N ? (CAMP_I & 3) : (CF.park & 3);
    rec_begin();
    poly(31, 0);
    BIND(0);
    if (tS) {
        BIND(tS); BEGIN(GL_QUADS);
        for (int k = 0; k < 4; k++) {
            float e = 38.5f, ax = k == 0 ? -e : k == 1 ? e : k == 2 ? e : -e, az = k == 0 ? -e : k == 1 ? -e : k == 2 ? e : e, bx = k == 0 ? e : k == 1 ? e : k == 2 ? -e : -e, bz = k == 0 ? -e : k == 1 ? e : k == 2 ? e : -e;
            C(255, 255, 255); T(0, 64); V(ax, -1, az); T(128, 64); V(bx, -1, bz); T(128, 0); V(bx, 24, bz); T(0, 0); V(ax, 24, az);
        }
        END(); BIND(0);
    }
    if (tL) {
        { static const unsigned char TINT[4][3] = { { 255, 255, 255 }, { 255, 238, 216 }, { 188, 170, 218 }, { 238, 234, 192 } };   /* each place has its own ground */
          BIND(tL); BEGIN(GL_QUADS); C(TINT[lm_which & 3][0], TINT[lm_which & 3][1], TINT[lm_which & 3][2]); }
        /* the ground: 8 big quads with the (repeating) tile texture laid 3 x 5 times across each, instead of 120 small quads.
         * The DS draws at most 6144 vertices a frame; the 480 floor vertices were part of why props and walls vanished. */
        for (int j = -1; j < 1; j++) for (int i = -2; i < 2; i++) { float tw = AX / 2.0f, td = AZ - 2.2f, x0 = i * tw, z0 = j * td; T(0, 0); V(x0, 0, z0); T(192, 0); V(x0 + tw, 0, z0); T(192, 320); V(x0 + tw, 0, z0 + td); T(0, 320); V(x0, 0, z0 + td); }
        END(); BIND(0);
    }
    /* Ground detail: oil stains and cracks a few millimetres above the floor. Seventeen flat quads, so the concrete
     * reads as used instead of as a clean tile field, and it costs well under a tenth of the vertex budget. */
    BEGIN(GL_QUADS);
    for (int i = 0; i < 7; i++) {
        float x = (-12.0f + i * 4.3f) * KX, z = (i * 3.7f - 9.0f) * KZ, w = 0.5f + (i & 3) * 0.14f, d = 0.36f + (i & 1) * 0.22f;
        C(40, 38, 36); V(x - w, 0.006f, z - d); V(x + w, 0.006f, z - d); V(x + w, 0.006f, z + d); V(x - w, 0.006f, z + d);
        C(54, 50, 47); V(x - w * 0.6f, 0.007f, z - d * 0.6f); V(x + w * 0.6f, 0.007f, z - d * 0.6f); V(x + w * 0.6f, 0.007f, z + d * 0.6f); V(x - w * 0.6f, 0.007f, z + d * 0.6f);
    }
    for (int i = 0; i < 10; i++) {
        float x = (-14.0f + i * 3.1f) * KX, z = (6.0f - i * 4.1f) * KZ, w = 0.035f, l = 0.45f + (i & 3) * 0.25f;
        C(30, 28, 26); V(x - w, 0.005f, z - l); V(x + w, 0.005f, z - l); V(x + w, 0.005f, z + l); V(x - w, 0.005f, z + l);
    }
    END();
    BEGIN(GL_QUADS);
    g_mark[0] = g_reclen;
    // sky backdrop: gradient walls far outside the plaza
    for (int k = 0; k < (tS ? 0 : 4); k++) {
        float e = 38.5f;
        float ax = k == 0 ? -e : k == 1 ? e : k == 2 ? e : -e, az = k == 0 ? -e : k == 1 ? -e : k == 2 ? e : e;
        float bx = k == 0 ? e : k == 1 ? e : k == 2 ? -e : -e, bz = k == 0 ? -e : k == 1 ? e : k == 2 ? e : -e;
        C(K->sky0[0], K->sky0[1], K->sky0[2]); V(ax, -1, az); V(bx, -1, bz); C(K->sky1[0], K->sky1[1], K->sky1[2]); V(bx, 30, bz); V(ax, 30, az);
    }
    g_mark[1] = g_reclen;
    for (int i = 0; i < (tS || is_new ? 0 : 14); i++) {                                              // far skyline
        float x0 = -38.0f + i * 5.43f, h = 8 + ((i * 37) % 11) * 1.6f, bw = 5.0f, bz = 38.5f;
        int g = 70 + (i * 23) % 40;
        C(g, g + 8, g + 30); V(x0, 0, -bz); V(x0 + bw, 0, -bz); V(x0 + bw, h, -bz); V(x0, h, -bz);
        C(g - 10, g, g + 24); V(x0, 0, bz); V(x0 + bw, 0, bz); V(x0 + bw, h * 0.8f, bz); V(x0, h * 0.8f, bz);
    }
    if (!is_new) { C(96, 110, 80); V(-39.0f, -0.02f, -39.0f); V(39.0f, -0.02f, -39.0f); V(39.0f, -0.02f, 39.0f); V(-39.0f, -0.02f, 39.0f); }   // grass beyond the walls
    g_mark[2] = g_reclen;
    // smooth concrete slab: 1.5 m tiles with per-corner tone variation
    for (int j = -5; j < (tL || is_new ? -5 : 5); j++) for (int i = -6; i < 6; i++) {
        float x0 = i * (AX / 6.0f), z0 = j * ((AZ - 2.2f) / 5.0f);
        int h0 = (i * 7 + j * 13) & 7, h1 = (i * 11 + j * 5) & 7;
        C(K->slab[0] + h0 * 2, K->slab[1] + h0 * 2, K->slab[2] + h0 * 2); V(x0, 0, z0);
        C(K->slab[0] - 4 + h1 * 2, K->slab[1] - 4 + h1 * 2, K->slab[2] - 4 + h1 * 2); V(x0 + AX / 6.0f, 0, z0);
        C(K->slab[0] + h1, K->slab[1] + h1, K->slab[2] + h1); V(x0 + AX / 6.0f, 0, z0 + (AZ - 2.2f) / 5.0f);
        C(K->slab[0] - 6 + h0, K->slab[1] - 6 + h0, K->slab[2] - 6 + h0); V(x0, 0, z0 + (AZ - 2.2f) / 5.0f);
    }
    END();
    if (qh > 0) {
    g_mark[3] = g_reclen;
    /* curved transitions: 12 slices along the true quarter circle as quad strips (shared vertices: about a fifth of the old
     * separate quads), plywood texture running down the arc, darker at the flat bottom and brighter at the lip */
    END(); BIND(tRamp);
    for (int s = -1; s <= 1; s += 2) {
        const int N = 12;
        for (int ix = 0; ix < 2; ix++) {                                        /* two wide panels, the texture repeats across them */
            float pw = AX, xa = -AX + ix * pw, xb = xa + pw, ua = ix * pw / 4.8f * 64, ub = (ix * pw + pw) / 4.8f * 64, arc = 0;
            BEGIN(GL_QUAD_STRIP);
            for (int k = 0; k <= N; k++) {
                float t = k / (float)N, y = qh * (1 - cosf(t * 1.5708f)), z = s * ((AZ - 4.2f) + 2 * sinf(t * 1.5708f));
                if (k) { float tp = (k - 1) / (float)N, yp = qh * (1 - cosf(tp * 1.5708f)), zp = s * ((AZ - 4.2f) + 2 * sinf(tp * 1.5708f)); arc += sqrtf((y - yp) * (y - yp) + (z - zp) * (z - zp)); }
                int c = 150 + (int)(t * 90); if (c > 255) c = 255; float v = arc / 1.2f * 16;
                C(c, c, c); T(ua, v); V(xa, y, z); T(ub, v); V(xb, y, z);
            }
            END();
        }
        /* the vertical end walls of the transition (side faces) so it is a solid ramp, not a thin sheet */
        BIND(0);
        for (int side = -1; side <= 1; side += 2) {
            float xx = side * AX; BEGIN(GL_QUAD_STRIP); C(96, 78, 52);
            for (int k = 0; k <= N; k++) { float t = k / (float)N, y = qh * (1 - cosf(t * 1.5708f)), z = s * ((AZ - 4.2f) + 2 * sinf(t * 1.5708f)); V(xx, 0, z); V(xx, y, z); }
            END();
        }
        BEGIN(GL_QUADS);
        C(116, 98, 66); V(-AX, qh, s * (AZ - 2.2f)); V(AX, qh, s * (AZ - 2.2f)); V(AX, qh, s * AZ); V(-AX, qh, s * AZ);          /* deck */
        C(80, 70, 50); V(-AX, 0, s * AZ); V(AX, 0, s * AZ); V(AX, qh, s * AZ); V(-AX, qh, s * AZ);
        END(); BIND(tRamp);
    }
    }
    BIND(0); BEGIN(GL_QUADS);
    END(); BIND(tRamp); BEGIN(GL_QUADS);                                     // kickers / spines and funboxes: plywood-panel texture, lit per face
    g_mark[4] = g_reclen;
    for (int ri = 0; ri < K->nramp; ri++) {
        const Ramp *r = &K->ramp[ri]; float x0 = r->x - r->hw, x1 = r->x + r->hw, h = r->h; int uw = (int)((x1 - x0) / 4.8f * 64);
        #define Q(c, ax, ay, az, bx, by, bz, cx, cy, cz, dx, dy, dz, vh) C(c, c, c); T(0, 0); V(ax, ay, az); T(uw, 0); V(bx, by, bz); T(uw, vh); V(cx, cy, cz); T(0, vh); V(dx, dy, dz)
        if (r->kind == 0) {
            int vh = (int)(sqrtf(h * h + r->hd * r->hd) / 1.2f * 16);
            Q(200, x0, 0, r->z - r->hd, x1, 0, r->z - r->hd, x1, h, r->z, x0, h, r->z, vh);
            Q(170, x0, 0, r->z + r->hd, x1, 0, r->z + r->hd, x1, h, r->z, x0, h, r->z, vh);
        } else {
            float td = r->hd * 0.4f; int vh = (int)(sqrtf(h * h + (r->hd - td) * (r->hd - td)) / 1.2f * 16), vt = (int)(td * 2 / 1.2f * 16);
            Q(205, x0, 0, r->z - r->hd, x1, 0, r->z - r->hd, x1, h, r->z - td, x0, h, r->z - td, vh);
            Q(235, x0, h, r->z - td, x1, h, r->z - td, x1, h, r->z + td, x0, h, r->z + td, vt);
            Q(172, x0, 0, r->z + r->hd, x1, 0, r->z + r->hd, x1, h, r->z + td, x0, h, r->z + td, vh);
        }
        #undef Q
    }
    END(); BIND(0); BEGIN(GL_QUADS);                                         // the ramp side walls stay flat colour
    g_mark[5] = g_reclen;
    for (int ri = 0; ri < K->nramp; ri++) {
        const Ramp *r = &K->ramp[ri]; float x0 = r->x - r->hw, x1 = r->x + r->hw, h = r->h;
        if (r->kind == 0) {
            C(120, 96, 64); V(x0, 0, r->z - r->hd); V(x0, 0, r->z + r->hd); V(x0, h, r->z); V(x0, h, r->z);
            V(x1, 0, r->z - r->hd); V(x1, 0, r->z + r->hd); V(x1, h, r->z); V(x1, h, r->z);
        } else {
            float td = r->hd * 0.4f;
            C(120, 96, 64); V(x0, 0, r->z - r->hd); V(x0, 0, r->z + r->hd); V(x0, h, r->z + td); V(x0, h, r->z - td);
            V(x1, 0, r->z - r->hd); V(x1, 0, r->z + r->hd); V(x1, h, r->z + td); V(x1, h, r->z - td);
        }
    }
    END();
    if (qh > 0) {
    g_mark[6] = g_reclen;
    for (int s = -1; s <= 1; s += 2) {                                         // coping pipes and deck railings
        box(-AX, (qh - 0.04f), s * (AZ - 2.2f) - 0.07f, AX, (qh + 0.1f), s * (AZ - 2.2f) + 0.07f, 200, 204, 214);
        for (int i = 0; i < 9; i += 2) box(-(AX - 0.2f) + i * (AX * 0.25f), qh, s * (AZ - 0.62f) - 0.05f, -(AX - 0.3f) + i * (AX * 0.25f), (qh + 1.0f), s * (AZ - 0.62f) + 0.05f, 60, 60, 70);   /* WP-7.163: the deck railing stands in to AZ - 0.62, leaving room between it and the facade for the sign layers */
        box(-AX, (qh + 0.95f), s * (AZ - 0.62f) - 0.05f, AX, (qh + 1.05f), s * (AZ - 0.62f) + 0.05f, 220, 180, 40);
    }
    }

    g_mark[7] = g_reclen;
    if (!is_new) for (int i = 0; i < 6; i++) box((-16 + i * 3.0f) * KX, 0.005f, -11.5f * KZ, (-16 + i * 3.0f) * KX + 0.15f, 0.02f, -11.5f * KZ + 4.0f, 240, 240, 240);   // parking lines
    if (!is_new) for (int i = -3; i < 3; i++) box(i * 6.0f * KX - 0.02f, 0.004f, -10 * KZ, i * 6.0f * KX + 0.02f, 0.012f, 10 * KZ, 110, 110, 116);       // expansion joints
    g_mark[8] = g_reclen;
    for (int i = 0; i < K->nrail; i++) {                                       // rails: round-ish bars on posts
        const Rail *r = &K->rail[i];
        float t = 0.05f;
        if (r->z0 == r->z1) {
            box(r->x0, r->h - t, r->z0 - t, r->x1, r->h + t, r->z0 + t, 214, 218, 232);
            for (float x = r->x0; x <= r->x1 + 0.01f; x += (r->x1 - r->x0) / 2) box(x - 0.04f, 0, r->z0 - 0.04f, x + 0.04f, r->h, r->z0 + 0.04f, 70, 74, 84);
        } else {
            box(r->x0 - t, r->h - t, r->z0, r->x0 + t, r->h + t, r->z1, 214, 218, 232);
            for (float z = r->z0; z <= r->z1 + 0.01f; z += (r->z1 - r->z0) / 2) box(r->x0 - 0.04f, 0, z - 0.04f, r->x0 + 0.04f, r->h, z + 0.04f, 70, 74, 84);
        }
    }
    g_mark[9] = g_reclen;
    for (int oi = 0; oi < K->nobs; oi++) {                                     // obstacles: dumpster (park 0/1) or a stair block (street)
        const Obst *o = &K->obs[oi]; int stairs = K->qh <= 0;
        if (!stairs) {
            box(o->x0, 0.12f, o->z0, o->x1, o->h, o->z1, 36, 96, 58); box(o->x0 - 0.05f, o->h - 0.2f, o->z0 - 0.05f, o->x1 + 0.05f, o->h - 0.14f, o->z1 + 0.05f, 26, 70, 44);
            box(o->x0 + 0.05f, o->h, o->z0 + 0.05f, (o->x0 + o->x1) / 2 - 0.02f, o->h + 0.12f, o->z1 - 0.05f, 30, 40, 36); box((o->x0 + o->x1) / 2 + 0.02f, o->h, o->z0 + 0.05f, o->x1 - 0.05f, o->h + 0.12f, o->z1 - 0.05f, 30, 40, 36);
            box(o->x0 + 0.2f, 0.5f, o->z1 - 0.01f, o->x1 - 0.2f, 0.62f, o->z1 + 0.02f, 240, 200, 40);
        } else {
            int n = 4; for (int s = 0; s < n; s++) { float hh = o->h * (s + 1) / n; box(o->x0, 0, o->z0 + (o->z1 - o->z0) * s / n, o->x1, hh, o->z0 + (o->z1 - o->z0) * (s + 1) / n, 150 - s * 6, 150 - s * 6, 156 - s * 6); }
            box(o->x0 - 0.05f, o->h, o->z1 - 0.05f, o->x1 + 0.05f, o->h + 0.06f, o->z1 + 0.05f, 220, 180, 40);
        }
    }
    if (!is_new) {
    g_mark[10] = g_reclen;
    // plaza walls with painted murals
    box(-AX - 0.3f, 0, -14 * KZ, -AX, 3, 14 * KZ, K->walls[0], K->walls[1], K->walls[2]); box(AX, 0, -14 * KZ, AX + 0.3f, 3, 14 * KZ, K->walls[0], K->walls[1], K->walls[2]);
    if (tWallL) {   /* the asset library's wall texture on the plaza walls, in place of flat colour: one quad per face */
        int uw = (int)(28.0f * KZ / 1.6f * 64), vh = (int)(3.0f / 1.6f * 64);
        BIND(tWallL); BEGIN(GL_QUADS); C(255, 255, 255);
        T(0, 0); V(-AX + 0.01f, 0, -14 * KZ); T(uw, 0); V(-AX + 0.01f, 0, 14 * KZ); T(uw, vh); V(-AX + 0.01f, 3, 14 * KZ); T(0, vh); V(-AX + 0.01f, 3, -14 * KZ);
        T(0, 0); V(AX - 0.01f, 0, 14 * KZ); T(uw, 0); V(AX - 0.01f, 0, -14 * KZ); T(uw, vh); V(AX - 0.01f, 3, -14 * KZ); T(0, vh); V(AX - 0.01f, 3, 14 * KZ);
        END(); BIND(0);
    }
    static const u8 MUR[6][3] = { { 230, 60, 120 }, { 40, 200, 220 }, { 250, 200, 40 }, { 120, 60, 200 }, { 60, 210, 90 }, { 240, 110, 40 } };
    for (int i = 0; i < 9; i++) {
        const u8 *m = MUR[i % 6], *n = MUR[(i + 2) % 6];
        float z0 = (-13 + i * 3.0f) * KZ, zl = 2.6f * KZ;
        /* murals painted flat on the side walls: one quad each (they were thin boxes, 20 vertices apiece) */
        BIND(0); BEGIN(GL_QUADS);
        C(m[0], m[1], m[2]); V(-AX + 0.02f, 0.3f, z0); V(-AX + 0.02f, 0.3f, z0 + zl); V(-AX + 0.02f, 2.6f, z0 + zl); V(-AX + 0.02f, 2.6f, z0);
        C(n[0], n[1], n[2]); V(-AX + 0.05f, 0.8f + (i % 3) * 0.4f, z0 + 0.4f); V(-AX + 0.05f, 0.8f + (i % 3) * 0.4f, z0 + zl - 0.5f); V(-AX + 0.05f, 1.6f + (i % 3) * 0.4f, z0 + zl - 0.5f); V(-AX + 0.05f, 1.6f + (i % 3) * 0.4f, z0 + 0.4f);
        C(n[0], n[1], n[2]); V(AX - 0.02f, 0.3f, z0); V(AX - 0.02f, 0.3f, z0 + zl); V(AX - 0.02f, 2.6f, z0 + zl); V(AX - 0.02f, 2.6f, z0);
        C(m[0], m[1], m[2]); V(AX - 0.05f, 1.0f, z0 + 0.3f); V(AX - 0.05f, 1.0f, z0 + zl - 0.3f); V(AX - 0.05f, 1.9f - (i % 2) * 0.4f, z0 + zl - 0.3f); V(AX - 0.05f, 1.9f - (i % 2) * 0.4f, z0 + 0.3f);
        END();
    }
    box(-AX, 3.2f, -AZ - 0.4f, AX, 7, -AZ - 0.1f, 70, 110, 190); box(-AX, 6.2f, -AZ - 0.1f, AX, 7, -AZ + 0.1f, 240, 240, 240);
    box(-6, 3.8f, -AZ + 0.1f, 6, 5.8f, -AZ + 0.2f, 230, 60, 120); box(-5.6f, 4.1f, -AZ + 0.2f, 5.6f, 5.5f, -AZ + 0.25f, 255, 240, 200);   // JH billboard
    box(-AX, 0, AZ + 0.1f, AX, 3.2f, AZ + 0.4f, K->walls[0], K->walls[1], K->walls[2]);   /* south wall: without it the follow camera looked into empty sky */
    if (tWallL) { int uw = (int)(2 * AX / 1.6f * 64), vh = (int)(3.2f / 1.6f * 64);
        BIND(tWallL); BEGIN(GL_QUADS); C(255, 255, 255); T(0, 0); V(-AX, 0, AZ + 0.09f); T(uw, 0); V(AX, 0, AZ + 0.09f); T(uw, vh); V(AX, 3.2f, AZ + 0.09f); T(0, vh); V(-AX, 3.2f, AZ + 0.09f); END(); BIND(0); }
    box(-6, 0.2f, AZ, 6, 3.0f, AZ + 0.1f, 120, 60, 120);                          /* poster on the south wall */
    box(-AX, 3.2f, AZ + 0.1f, AX, 6, AZ + 0.4f, 190, 150, 110);
    g_mark[11] = g_reclen;
    // lamp posts with glowing heads, planters with trees
    for (int i = 0; i < 4; i++) {
        float x = (-15 + i * 9.0f) * KX, lz = -10.2f * KZ;
        box(x, 0, lz, x + 0.16f, 4, lz + 0.16f, 60, 62, 70); prop(x - 0.05f, lz - 0.05f, x + 0.21f, lz + 0.21f, 4);
        box(x - 0.5f, 4, lz - 0.2f, x + 0.6f, 4.12f, lz + 0.3f, 60, 62, 70);
        box(x - 0.4f, 3.92f, lz - 0.12f, x + 0.5f, 4.0f, lz + 0.22f, 255, 244, 190);
    }
    for (int i = 0; i < 3; i++) {
        float x = (-12 + i * 12.0f) * KX, z = 9.5f * KZ;
        box(x - 0.8f, 0, z - 0.8f, x + 0.8f, 0.5f, z + 0.8f, 130, 130, 140); prop(x - 0.8f, z - 0.8f, x + 0.8f, z + 0.8f, 0.85f);
        /* a knee-high flower bed, not a tree: a tall planter used to swallow the follow camera */
        box(x - 0.7f, 0.5f, z - 0.7f, x + 0.7f, 0.85f, z + 0.7f, 90, 70, 40);
        box(x - 0.5f, 0.8f, z - 0.5f, x + 0.1f, 1.0f, z + 0.1f, 60, 150, 70);
        box(x + 0.1f, 0.8f, z - 0.3f, x + 0.6f, 0.95f, z + 0.5f, 200, 90, 120);
    }
    g_mark[12] = g_reclen;
    for (int i = 0; i < 2; i++) {                                              // benches
        float x = (-6 + i * 12.0f) * KX, bz = 7.6f * KZ;
        box(x - 1, 0.42f, bz, x + 1, 0.5f, bz + 0.5f, 150, 100, 60); prop(x - 1, bz, x + 1, bz + 0.5f, 0.5f);
        box(x - 0.9f, 0, bz + 0.1f, x - 0.8f, 0.42f, bz + 0.4f, 60, 60, 66); box(x + 0.8f, 0, bz + 0.1f, x + 0.9f, 0.42f, bz + 0.4f, 60, 60, 66);
    }
    }
    g_mark[13] = g_reclen;
    if (is_new) {
        if (is_mall) geo_mall(); else if (is_prison) geo_prison(); else if (is_mountain) geo_mountain(); else if (is_cinema) geo_cinema(); else geo_leather();
        lmx = lmz = 900; lux = 1; luz = 0; lvx = 0; lvz = 1; lm_su = lm_sh = 1;
    } else { level_dress(lm_which); landmarks(lm_which); }
    g_mark[14] = g_reclen;
    draw_extras();
    g_mark[15] = g_reclen;
    dl_park = rec_end(); g_prop_on = 0;
    rec_pool(NULL);
}
static const char *LWORD = "SKATERS";
static int goal_ok(int i)
{
    const Goal *g = &PK->goal[i]; int target = g->type == 0 && CF.goal ? CF.goal : g->val;
    switch (g->type) { case 0: return score >= target; case 1: return letters == 127; case 2: return did_dumpster; case 3: return best_combo >= g->val; case 4: return best_grind >= g->val; case 5: return best_manual >= g->val; default: return best_spin >= g->val; }
}
/* trim text to a pixel width: goal text and coach names come from the editor, so their length is not fixed */
static void fitw(char *s, int px, const u8 *font)
{
    int n = (int)strlen(s);
    while (n > 0 && text_width(font, s) > px) s[--n] = 0;
}
/* ---------------------------------------------------------------- gabagool slices, solid things, the overhead map and the touch buttons */
static void skate_draw(void);
/* What the pick-ups are. 0: the gabagool slices of Tony Soprano Pro Skater (five a level). 1: the ICW Jabroni Hawk
 * build - three packs of Marlboro Reds and three Monster Energy cans, on -DPICK_STYLE=1. The count and every message
 * follow the switch, so a game only decides which items it has. */
#ifndef PICK_STYLE
#define PICK_STYLE 0
#endif
#if PICK_STYLE
#define GBN 6
#define PICK_WORD "PICK-UPS"
#else
#define GBN 5
#define PICK_WORD "GABAGOOL"
#endif
/* the cinema level's five pick-ups are film reels instead of gabagool slices */
static const char *pick_word(void) { return PICK_STYLE ? PICK_WORD : (is_cinema ? "FILM REELS" : "GABAGOOL"); }
static float GB[GBN][3]; static unsigned gb_got; static int gb_n, gb_count;
/* Second collectible trail: five green cash rolls on the outer line, 200 each and +2500 for all five. */
#define CBN 5
static float CB[CBN][3]; static unsigned cb_got; static int cb_n, cb_count;
/* The rideable surface under a pickup (the same shapes surf() uses, but without a deck overhead like the mall balcony): the
 * slice floats 1.15 m over whatever is there, so one over a ramp rides above the ramp instead of sitting inside it. */
static float gb_surf(float x, float z)
{
    float az = fabsf(z), qh = PK->qh, best = 0;
    if (qh > 0) {
        if (az >= AZ - 4.2f && az < AZ - 2.2f) { float u = (az - (AZ - 4.2f)) * 0.5f; if (u > 0.985f) u = 0.985f; return qh * (1 - sqrtf(1 - u * u)); }
        if (az >= AZ - 2.2f) return qh;
    }
    for (int oi = 0; oi < PK->nobs; oi++) { const Obst *o = &PK->obs[oi]; if (x > o->x0 && x < o->x1 && z > o->z0 && z < o->z1 && o->h > best) best = o->h; }
    for (int i = 0; i < nXB; i++) { const XBox *b = &XB[i]; if (b->floor != 1 && x > b->x0 && x < b->x1 && z > b->z0 && z < b->z1 && b->h > best) best = b->h; }
    for (int i = 0; i < nXW; i++) { const XWedge *w = &XW[i]; if (x > w->xa && x < w->xb && z > w->za && z < w->zb) { float h = xw_h(w, x, z, 0); if (h > best) best = h; } }
    for (int i = 0; i < PK->nramp; i++) {
        const Ramp *r = &PK->ramp[i]; float dx = x - r->x, adz = fabsf(z - r->z);
        if (fabsf(dx) >= r->hw || adz >= r->hd) continue;
        float h;
        if (r->kind == 0) h = r->h * (1 - adz / r->hd);
        else { float td = r->hd * 0.4f; h = adz < td ? r->h : r->h * (r->hd - adz) / (r->hd - td); }
        if (h > best) best = h;
    }
    if (is_mountain) return best + sbase(z);
    return best;
}
/* Five slices a level, in one trail down the run. It used to be a ring round the area plus one over every rail and ramp (18),
 * which read as pick-up chores in a skating game rather than a line. Skate the middle and they come to you. */
static void gb_place(void)
{
    gb_n = 0; gb_got = 0; gb_count = 0;
    for (int i = 0; i < GBN; i++) {
        float t = (i + 1.0f) / (GBN + 1.0f);
        float z = -(AZ - 7.0f) + t * 2.0f * (AZ - 7.0f);          /* spread down the whole run, in order */
        float x = sinf(i * 1.15f + 0.6f) * 2.4f;                   /* a gentle slalom, so the trail reads as a line to follow */
        float dz = z < 0 ? 2.0f : -2.0f;
        for (int k = 0; k < 16; k++) {                             /* never inside a block, a prop or a gap: step the same way until clear */
            int in = 0;
            for (int oi = 0; oi < PK->nobs; oi++) { const Obst *o = &PK->obs[oi]; if (x > o->x0 - 1 && x < o->x1 + 1 && z > o->z0 - 1 && z < o->z1 + 1) in = 1; }
            for (int bi = 0; bi < nXB; bi++) { const XBox *b = &XB[bi]; if (b->floor != 1 && x > b->x0 - 0.8f && x < b->x1 + 0.8f && z > b->z0 - 0.8f && z < b->z1 + 0.8f) in = 1; }
            if (in_pit(x, z)) in = 1;
            if (!in) break; z += dz;
        }
        GB[gb_n][0] = x; GB[gb_n][1] = gb_surf(x, z) + 1.15f; GB[gb_n][2] = z; gb_n++;
    }
}
static void cb_place(void)
{
    cb_n = 0; cb_got = 0; cb_count = 0;
    for (int i = 0; i < CBN; i++) {
        float t = (i + 0.5f) / CBN;
        float z = -(AZ - 7.0f) + t * 2.0f * (AZ - 7.0f);
        float x = ((i & 1) ? 1.0f : -1.0f) * (AX * 0.34f + 0.8f * sinf(i * 1.9f));
        float dz = z < 0 ? 1.8f : -1.8f;
        for (int k = 0; k < 16; k++) {
            int in = 0;
            for (int oi = 0; oi < PK->nobs; oi++) { const Obst *o = &PK->obs[oi]; if (x > o->x0 - 1 && x < o->x1 + 1 && z > o->z0 - 1 && z < o->z1 + 1) in = 1; }
            for (int bi = 0; bi < nXB; bi++) { const XBox *b = &XB[bi]; if (b->floor != 1 && x > b->x0 - 0.8f && x < b->x1 + 0.8f && z > b->z0 - 0.8f && z < b->z1 + 0.8f) in = 1; }
            for (int wi = 0; wi < nXW; wi++) { const XWedge *w = &XW[wi]; if (x > w->xa - 0.8f && x < w->xb + 0.8f && z > w->za - 0.8f && z < w->zb + 0.8f) in = 1; }
            if (in_pit(x, z)) in = 1;
            if (!in) break;
            z += dz;
            if (z > AZ - 3.0f || z < -(AZ - 3.0f)) { z = z < 0 ? -(AZ - 5.0f) : AZ - 5.0f; break; }
        }
        if (x > AX - 1.4f) x = AX - 1.4f; if (x < -(AX - 1.4f)) x = -(AX - 1.4f);
        CB[cb_n][0] = x; CB[cb_n][1] = gb_surf(x, z) + 1.0f; CB[cb_n][2] = z; cb_n++;
    }
}
static void gb_draw(void)
{
    for (int i = 0; i < gb_n; i++) if (!((gb_got >> i) & 1)) {
        glPushMatrix(); glTranslatef(GB[i][0] * SC, (GB[i][1] + sinf(frame * 0.08f + i) * 0.12f) * SC, GB[i][2] * SC); glRotateY(frame * 3 + i * 40); glRotateX(-55);
#if PICK_STYLE
        if ((i & 1) == 0) {                         /* a pack of Marlboro Reds: white box, red lid, red chevron */
            box(-0.09f, -0.13f, -0.05f, 0.09f, 0.13f, 0.05f, 242, 240, 236);
            box(-0.091f, 0.05f, -0.051f, 0.091f, 0.13f, 0.051f, 198, 30, 34);
            box(-0.04f, -0.03f, -0.052f, 0.04f, 0.01f, 0.052f, 198, 30, 34);
        } else {                                    /* a Monster Energy can: black body, green claw, silver top */
            box(-0.07f, -0.14f, -0.07f, 0.07f, 0.14f, 0.07f, 24, 26, 24);
            box(-0.071f, -0.05f, -0.045f, 0.071f, 0.05f, 0.045f, 62, 222, 92);
            box(-0.06f, 0.14f, -0.06f, 0.06f, 0.165f, 0.06f, 196, 200, 206);
        }
#else
        if (is_cinema) {                            /* a film reel: two flanges, dark wound film and a gold hub (WP-7.150) */
            box(-0.24f, -0.22f, -0.24f, 0.24f, -0.15f, 0.24f, 60, 60, 70);
            box(-0.24f, 0.15f, -0.24f, 0.24f, 0.22f, 0.24f, 60, 60, 70);
            box(-0.20f, -0.15f, -0.20f, 0.20f, 0.15f, 0.20f, 28, 24, 26);
            box(-0.08f, -0.24f, -0.08f, 0.08f, 0.24f, 0.08f, 220, 180, 60);
        } else {
            box(-0.34f, -0.025f, -0.22f, 0.34f, 0.025f, 0.22f, 214, 64, 78);              /* the slice: cured red meat */
            box(-0.20f, 0.025f, -0.03f, 0.22f, 0.04f, 0.03f, 250, 226, 214);              /* fat marbling */
            box(-0.28f, 0.025f, 0.10f, 0.10f, 0.04f, 0.14f, 250, 226, 214); box(-0.05f, 0.025f, -0.15f, 0.30f, 0.04f, -0.11f, 250, 226, 214);
        }
#endif
        glPopMatrix(1);
    }
}
static void cb_draw(void)
{
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(4)); glBindTexture(0, 0);
    for (int i = 0; i < cb_n; i++) if (!((cb_got >> i) & 1)) {
        glPushMatrix(); glTranslatef(CB[i][0] * SC, (CB[i][1] + sinf(frame * 0.09f + i) * 0.12f) * SC, CB[i][2] * SC); glRotateY(frame * 4 + i * 45);
        box(-0.17f, -0.05f, -0.10f, 0.17f, 0.05f, 0.10f, 36, 170, 74);             /* green cash roll */
        box(-0.18f, -0.02f, -0.11f, 0.18f, 0.02f, 0.11f, 238, 232, 206);            /* paper band */
        box(-0.10f, 0.05f, -0.07f, 0.10f, 0.07f, 0.07f, 22, 120, 54);
        glPopMatrix(1);
    }
}
static void gb_collect(void)
{
    for (int i = 0; i < gb_n; i++) if (!((gb_got >> i) & 1)) {
        float dx = GB[i][0] - sx, dy = GB[i][1] - (sy + 0.9f), dz = GB[i][2] - sz;
        if (dx * dx + dy * dy + dz * dz < 2.0f) {
            gb_got |= 1u << i; gb_count++; score += 150; sfx_blip(1175, 90); sfx_blip(1568, 90);
            if (gb_count == gb_n) { score += 3000; say(PICK_STYLE ? "ALL SIX PICKED UP! +3000" : is_cinema ? "ALL FILM REELS! +3000" : "ALL GABAGOOL! +3000"); } else { char b[40]; sprintf(b, "%s %d/%d", pick_word(), gb_count, gb_n); say(b); }
        }
    }
}
static void cb_collect(void)
{
    for (int i = 0; i < cb_n; i++) if (!((cb_got >> i) & 1)) {
        float dx = CB[i][0] - sx, dy = CB[i][1] - (sy + 0.9f), dz = CB[i][2] - sz;
        if (dx * dx + dy * dy + dz * dz < 2.0f) {
            cb_got |= 1u << i; cb_count++; score += 200; sfx_blip(1245, 90);
            if (cb_count == cb_n) { score += 2500; say("ALL CASH! +2500"); } else { char b[32]; sprintf(b, "CASH %d/%d", cb_count, cb_n); say(b); }
        }
    }
}
/* things the skater cannot ride through at height y: obstacle blocks (unless he is above them) and the landmark building. */
static int solid_at(float x, float z, float y, float m)
{
    float yr = y - sbase(z);                        /* mountain: blocks sit on the slope, so compare heights relative to it */
    for (int oi = 0; oi < PK->nobs; oi++) { const Obst *o = &PK->obs[oi]; if (x > o->x0 - m && x < o->x1 + m && z > o->z0 - m && z < o->z1 + m && yr < o->h - 0.1f) return oi + 1; }
    for (int i = 0; i < nXB; i++) { const XBox *b = &XB[i]; if (b->floor != 1 && x > b->x0 - m && x < b->x1 + m && z > b->z0 - m && z < b->z1 + m && yr < b->h - 0.1f) return 200 + i; }
    for (int i = 0; i < nXW; i++) { const XWedge *w = &XW[i]; if (x > w->xa - m && x < w->xb + m && z > w->za - m && z < w->zb + m && yr < xw_h(w, x, z, 0) - 0.25f) return 300 + i; }
    float dx = x - lmx, dz = z - lmz, u = dx * lux + dz * luz, v = dx * lvx + dz * lvz;
    if (fabsf(u) < 4.6f * lm_su + m && v > -0.1f * lm_su - m && v < 2.3f * lm_su + m && y < 7.0f * lm_sh) return 100;
    return 0;
}
static void solid_centre(int hit, float *cx, float *cz)
{
    if (hit >= 300) { const XWedge *w = &XW[hit - 300]; *cx = (w->xa + w->xb) * 0.5f; *cz = (w->za + w->zb) * 0.5f; }
    else if (hit >= 200) { const XBox *b = &XB[hit - 200]; *cx = (b->x0 + b->x1) * 0.5f; *cz = (b->z0 + b->z1) * 0.5f; }
    else if (hit >= 100) { *cx = lmx + lvx * 0.9f * lm_su; *cz = lmz + lvz * 0.9f * lm_su; }
    else { const Obst *o = &PK->obs[hit - 1]; *cx = (o->x0 + o->x1) * 0.5f; *cz = (o->z0 + o->z1) * 0.5f; }
}
/* WP-7.163: the nearest tall wall face a skater in the air can wall ride: a side of a solid box or prop (mall shop
 * blocks, food court walls, dumpsters) within WALL_REACH of his centre. A face counts as a wall when it is at
 * least 0.7 m above his feet and at least 1 m long (posts and low ledges are not). Sets the face normal pointing
 * into the park, its plane and the heading along it (the way he is going, or +x / +z when square to it). */
static int wr_face(float x, float z, float y)
{
    float best = WALL_REACH, bx0 = 0, bx1 = 0, bz0 = 0, bz1 = 0; int side = -1, id = 0;
    float fx = sinf(yaw / DEG), fz = cosf(yaw / DEG);
    for (int pass = 0; pass < 2; pass++) {
        int nb = pass ? nXB : PK->nobs;
        for (int i = 0; i < nb; i++) {
            float x0, x1, z0, z1, h;
            if (pass) { const XBox *b = &XB[i]; if (b->floor == 1) continue; x0 = b->x0; z0 = b->z0; x1 = b->x1; z1 = b->z1; h = b->h; }
            else { const Obst *o = &PK->obs[i]; x0 = o->x0; z0 = o->z0; x1 = o->x1; z1 = o->z1; h = o->h; }
            if (h < y + 0.7f) continue;                          /* too low to ride beside */
            if (x1 - x0 < 1.0f && z1 - z0 < 1.0f) continue;      /* a post or a small prop, not a wall */
            float d = best; int fd = -1;
            if (z > z0 - 0.05f && z < z1 + 0.05f) {
                if (x0 - x >= 0 && x0 - x < d) { d = x0 - x; fd = 0; }
                if (x - x1 >= 0 && x - x1 < d) { d = x - x1; fd = 1; }
            }
            if (x > x0 - 0.05f && x < x1 + 0.05f) {
                if (z0 - z >= 0 && z0 - z < d) { d = z0 - z; fd = 2; }
                if (z - z1 >= 0 && z - z1 < d) { d = z - z1; fd = 3; }
            }
            if (fd < 0) continue;
            /* a face whose heading runs straight into another solid (a corner) cannot be ridden */
            float ax = fd < 2 ? x : x + (fx >= 0 ? 0.45f : -0.45f), az2 = fd < 2 ? z + (fz >= 0 ? 0.45f : -0.45f) : z;
            if (solid_at(ax, az2, y, 0.25f)) continue;
            best = d; side = fd; id = pass ? 200 + i : i + 1; bx0 = x0; bx1 = x1; bz0 = z0; bz1 = z1;
        }
    }
    if (side < 0) return 0;
    if (side < 2) { wr_nx = side == 0 ? -1.0f : 1.0f; wr_nz = 0; wr_c = side == 0 ? -bx0 : bx1; wr_tx = 0; wr_tz = fz >= 0 ? 1.0f : -1.0f; wr_yaw = atan2f(wr_tx, wr_tz) * DEG; }
    else { wr_nx = 0; wr_nz = side == 2 ? -1.0f : 1.0f; wr_c = side == 2 ? -bz0 : bz1; wr_tz = 0; wr_tx = fx >= 0 ? 1.0f : -1.0f; wr_yaw = fx >= 0 ? 90.0f : -90.0f; }
    wr_hit = id;
    return 1;
}

#define MAPX 4
#define MAPY 26
#define MAPW 128
#define MAPH 116
static u16 mapbuf[MAPW * MAPH];
static float map_sc = 3.5f; static int map_sg = 1;
static int mpx(float x) { return MAPX + MAPW / 2 + (int)(map_sg * x * map_sc); }
static int mpy(float z) { return MAPY + MAPH / 2 + (int)(map_sg * z * map_sc); }
static void mline(u16 *d, int x0, int y0, int x1, int y1, u16 c)
{
    int ax = x1 > x0 ? x1 - x0 : x0 - x1, ay = y1 > y0 ? y1 - y0 : y0 - y1, n = ax > ay ? ax : ay; if (!n) n = 1;
    for (int i = 0; i <= n; i++) { int x = x0 + (x1 - x0) * i / n, y = y0 + (y1 - y0) * i / n; fill_rect(d, x, y, x + 2, y + 2, c); }
}
static void mrect(u16 *d, float xa, float za, float xb, float zb, u16 c)
{
    int x0 = mpx(xa), x1 = mpx(xb), y0 = mpy(za), y1 = mpy(zb); if (x0 > x1) { int t = x0; x0 = x1; x1 = t; } if (y0 > y1) { int t = y0; y0 = y1; y1 = t; }
    fill_rect(d, x0, y0, x1 + 1, y1 + 1, c);
}
static void map_build(void)                       /* the area seen from above, drawn once per level and copied in on every HUD pass */
{
    map_sg = cosf(PK->yaw / DEG) < 0 ? 1 : -1;      /* north-up for the way the skater faces at the start, like the camera sees it */
    map_sc = (is_mall || is_new) ? 1.75f : 3.5f;     /* indoor and new levels are big: fit the whole plan in the 128 x 116 map */
    u16 *d = ui_back;
    fill_rect(d, MAPX - 2, MAPY - 2, MAPX + MAPW + 2, MAPY + MAPH + 2, RGB15(8, 8, 10));
    fill_rect(d, MAPX, MAPY, MAPX + MAPW, MAPY + MAPH, RGB15(PK->slab[0] * 2 / 5 >> 3, PK->slab[1] * 2 / 5 >> 3, PK->slab[2] * 2 / 5 >> 3));
    if (PK->qh > 0) { u16 c = RGB15(PK->deck[0] >> 3, PK->deck[1] >> 3, PK->deck[2] >> 3); mrect(d, -17.5f, 12, 17.5f, 15.8f, c); mrect(d, -17.5f, -15.8f, 17.5f, -12, c); }
    for (int i = 0; i < PK->nramp; i++) { const Ramp *r = &PK->ramp[i]; mrect(d, r->x - r->hw, r->z - r->hd, r->x + r->hw, r->z + r->hd, r->kind ? RGB15(20, 16, 8) : RGB15(24, 20, 10)); }
    for (int i = 0; i < PK->nobs; i++) { const Obst *o = &PK->obs[i]; mrect(d, o->x0, o->z0, o->x1, o->z1, PK->qh > 0 ? RGB15(6, 20, 10) : RGB15(22, 18, 6)); }
    for (int i = 0; i < nXB; i++) { const XBox *b = &XB[i]; mrect(d, b->x0, b->z0, b->x1, b->z1, b->floor ? RGB15(14, 14, 20) : RGB15(20, 20, 24)); }
    for (int i = 0; i < nXG; i++) { const XGap *g = &XG[i]; if (g->pit) mrect(d, g->x0, g->z0, g->x1, g->z1, RGB15(4, 12, 28)); else mrect(d, g->x0, g->z0, g->x1, g->z1, RGB15(6, 16, 31)); }
    for (int i = 0; i < nXW; i++) { const XWedge *w = &XW[i]; mrect(d, w->xa, w->za, w->xb, w->zb, w->esc ? RGB15(22, 22, 26) : RGB15(24, 20, 10)); }
    for (int i = 0; i < PK->nrail; i++) { const Rail *r = &PK->rail[i]; mline(d, mpx(r->x0), mpy(r->z0), mpx(r->x1), mpy(r->z1), r->kind == 2 ? RGB15(14, 14, 18) : RGB15(26, 28, 31)); }
    for (int y = 0; y < MAPH; y++) memcpy(&mapbuf[y * MAPW], &d[(MAPY + y) * 256 + MAPX], MAPW * 2);
}
static void hud_btn(u16 *d, int x0, int y0, int x1, int y1, const char *s, u16 col, u16 txt)
{
    fill_rect(d, x0, y0, x1, y1, RGB15(3, 3, 6)); fill_rect(d, x0, y0, x1, y0 + 1, col); fill_rect(d, x0, y1 - 1, x1, y1, col); fill_rect(d, x0, y0, x0 + 1, y1, col); fill_rect(d, x1 - 1, y0, x1, y1, col);
    draw_text_c(d, font_ui_bin, (x0 + x1) / 2, y0 + (y1 - y0) / 2 - 4, s, txt);
}
#define BT_X0 138
#define BT_X1 252
#define BT_TY0 102
#define BT_TY1 120
#define BT_MY0 124
#define BT_MY1 142
#define LIP_SET 20            /* lip tricks sit at gtype 20..27, clear of the 15 rail grinds at 0..14 */
#define LIP_COUNT 8
#define IS_LIP(t)  ((t) >= LIP_SET && (t) < LIP_SET + LIP_COUNT)
#define IS_RAIL(t) ((t) >= 0 && !IS_LIP(t))
static int menu_arm;                              /* the MENU button needs a second tap, so a stray touch does not throw the run away */
static void skate_hud(void)
{
    u16 *real = fb; fb = ui_back;
    for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(3, 2 + y / 48, 6 + y / 24));
    fill_rect(fb, 0, 0, 256, 22, RGB15(18, 6, 26)); fill_rect(fb, 0, 22, 256, 24, RGB15(8, 28, 12));
    char t[32]; strcpy(t, CF.title); fitw(t, 170, font_big_bin);              /* a 31-char title would run off the screen */
    draw_text_c(fb, font_big_bin, 128, 2, t, RGB15(31, 31, 31));
    char b[64];
    draw_text(fb, font_big_bin, 216, 4, "", RGB15(0, 0, 0));
    if (free_mode) strcpy(b, "FREE"); else sprintf(b, "%d:%02d", timer / 3600, (timer / 60) % 60); draw_text(fb, font_big_bin, free_mode ? 208 : 216, 4, b, timer < 600 ? RGB15(31, 10, 10) : RGB15(31, 31, 31));
    /* overhead map: the red cross is where you are */
    fill_rect(fb, MAPX - 2, MAPY - 2, MAPX + MAPW + 2, MAPY + MAPH + 2, RGB15(8, 8, 10));
    for (int y = 0; y < MAPH; y++) memcpy(&fb[(MAPY + y) * 256 + MAPX], &mapbuf[y * MAPW], MAPW * 2);
    for (int i = 0; i < 7; i++) if (!((letters >> i) & 1)) {   /* a letter is a letter, not a gold coin: badge + the glyph */
        int x = mpx(LET[i][0]), y = mpy(LET[i][2]); char s[2] = { LWORD[i], 0 };
        fill_rect(fb, x - 6, y - 7, x + 6, y + 7, RGB15(3, 2, 1));
        fill_rect(fb, x - 5, y - 6, x + 5, y + 6, RGB15(31, 27, 4));
        draw_text(fb, font_ui_bin, x - 4, y - 7, s, RGB15(3, 2, 1));
    }
    for (int i = 0; i < gb_n; i++) if (!((gb_got >> i) & 1)) { int x = mpx(GB[i][0]), y = mpy(GB[i][2]); fill_rect(fb, x - 1, y - 1, x + 2, y + 2, RGB15(31, 12, 20)); }
    for (int i = 0; i < cb_n; i++) if (!((cb_got >> i) & 1)) { int x = mpx(CB[i][0]), y = mpy(CB[i][2]); fill_rect(fb, x - 1, y - 2, x + 2, y + 2, RGB15(8, 31, 12)); }
    {
        int cx = mpx(sx), cy = mpy(sz); if (cx < MAPX + 5) cx = MAPX + 5; if (cx > MAPX + MAPW - 6) cx = MAPX + MAPW - 6; if (cy < MAPY + 5) cy = MAPY + 5; if (cy > MAPY + MAPH - 6) cy = MAPY + MAPH - 6;
        fill_rect(fb, cx - 5, cy - 2, cx + 6, cy + 3, RGB15(31, 31, 31)); fill_rect(fb, cx - 2, cy - 5, cx + 3, cy + 6, RGB15(31, 31, 31));
        fill_rect(fb, cx - 4, cy - 1, cx + 5, cy + 2, RGB15(31, 2, 2)); fill_rect(fb, cx - 1, cy - 4, cx + 2, cy + 5, RGB15(31, 2, 2));
        int hx = cx + (int)(map_sg * sinf(yaw / DEG) * 9), hy = cy + (int)(map_sg * cosf(yaw / DEG) * 9); fill_rect(fb, hx - 1, hy - 1, hx + 2, hy + 2, RGB15(31, 31, 31));   /* white: gold now means a letter */
    }
    /* right column: score, gabagool, letters, cash, special / balance, buttons */
    draw_text(fb, font_ui_bin, BT_X0, 27, "SCORE", RGB15(22, 22, 28)); sprintf(b, "%d", score); draw_text(fb, font_big_bin, BT_X0, 36, b, RGB15(31, 27, 8));
    if (sw) draw_text(fb, font_ui_bin, 210, 27, "SWITCH", RGB15(31, 26, 4));
    sprintf(b, "%s %d/%d", pick_word(), gb_count, gb_n); draw_text(fb, font_ui_bin, BT_X0, 54, b, RGB15(31, 14, 22));
    for (int i = 0; i < 7; i++) { char s[2] = { LWORD[i], 0 }; draw_text(fb, font_ui_bin, BT_X0 + i * 12, 65, s, (letters >> i) & 1 ? RGB15(31, 27, 6) : RGB15(9, 9, 13)); }
    sprintf(b, "CASH %d/%d", cb_count, cb_n); draw_text(fb, font_ui_bin, BT_X0, 75, b, RGB15(12, 31, 16));
    if (grind >= 0 || manual) {
        float bb = grind >= 0 ? (IS_LIP(gtype) ? lbal : gbal) : mbal;
        draw_text(fb, font_ui_bin, BT_X0, 84, grind >= 0 ? (IS_LIP(gtype) ? "LIP BAL" : "GRIND BAL") : "MANUAL BAL", RGB15(22, 22, 28));
        fill_rect(fb, BT_X0, 93, BT_X1, 100, RGB15(4, 4, 6)); fill_rect(fb, 194, 91, 196, 101, RGB15(20, 20, 20));
        int bx = 195 + (int)(bb * 54); fill_rect(fb, bx - 3, 90, bx + 3, 101, fabsf(bb) > 0.7f ? RGB15(31, 8, 8) : RGB15(10, 31, 12));
    } else {
        draw_text(fb, font_ui_bin, BT_X0, 84, special >= 100 ? "SPECIAL READY!" : "SPECIAL", special >= 100 ? RGB15(31, 26, 4) : RGB15(22, 22, 28));
        fill_rect(fb, BT_X0, 93, BT_X1, 100, RGB15(4, 4, 6)); fill_rect(fb, BT_X0 + 1, 94, BT_X0 + 1 + special * 112 / 100, 99, special >= 100 ? RGB15(31, 26, 4) : RGB15(8, 16, 28));
    }
    hud_btn(fb, BT_X0, BT_TY0, BT_X1, BT_TY1, "TRICKS", RGB15(31, 24, 8), RGB15(31, 27, 10));
    hud_btn(fb, BT_X0, BT_MY0, BT_X1, BT_MY1, menu_arm ? "TAP AGAIN: LEVELS" : "LEVEL SELECT", menu_arm ? RGB15(31, 6, 6) : RGB15(10, 22, 31), menu_arm ? RGB15(31, 20, 20) : RGB15(20, 26, 31));
    /* goals and the current combo */
    for (int i = 0; i < 3; i++) { char gl[64]; int ok = goal_ok(i); if (PK->goal[i].type == 0) sprintf(gl, "%s SCORE %d", ok ? "OK" : "-", CF.goal ? CF.goal : PK->goal[i].val); else { sprintf(gl, "%s %s", ok ? "OK" : "-", PK->goal[i].text); } fitw(gl, 246, font_ui_bin); draw_text(fb, font_ui_bin, 4, 145 + i * 10, gl, ok ? RGB15(10, 31, 12) : RGB15(22, 22, 28)); }
    fill_rect(fb, 0, 175, 256, 192, RGB15(2, 2, 4)); fill_rect(fb, 0, 175, 256, 176, RGB15(8, 28, 12));
    if (combo_n) { sprintf(b, "%d x %d", combo_pts, combo_n); draw_text(fb, font_big_bin, 4, 176, b, RGB15(12, 31, 14)); char cs[40]; strcpy(cs, combo_str); fitw(cs, 150, font_ui_bin); draw_text(fb, font_ui_bin, 100, 180, cs, RGB15(31, 31, 31)); }
    else if (msg_t) { char m[40]; strcpy(m, msg); fitw(m, 246, font_big_bin); draw_text(fb, font_big_bin, 4, 176, m, RGB15(31, 31, 31)); }
    fb = real; ui_flip(fb);
}
/* The move list: opened with the TRICKS button, pauses the run until BACK (or B) is tapped.
 * It follows the owner's list, section for section and key on top with the move under it. Every row is a move this
 * engine really does on this pad. The air spin is on LEFT and RIGHT, as the owner asked: the direction buttons turn
 * him and the two top shoulder buttons stay L and R. */
typedef struct { const char *title, *note; const char *row[16][2]; int n; } MovePage;
static const char *type_name(int t) { static const char *N[8] = { "GRAB", "FLIP", "GRIND", "MANUAL", "MISC", "LIP", "FLATLAND", "TOUCH" }; return (t >= 0 && t < 8) ? N[t] : "?"; }
#define NMOVE ((int)(sizeof MOVE_PAGES / sizeof MOVE_PAGES[0]))
static const MovePage MOVE_PAGES[] = {
    { "SKATER AND BOARD CONTROLS", "HOLD UP IN AIR: LEVEL OUT. DOWN: TILT", {
        { "UP", "PUSH, ROLL FASTER" },
        { "LEFT/RIGHT", "STEER. AIR: SPIN; 2 TAPS: 180" },
        { "DOWN", "BRAKE, ROLL BACK" },
        { "B", "OLLIE. HOLD LONGER: HIGHER" },
        { "L / R", "NATAS SPIN ON A WALL" },
        { "R", "REVERT, LEVEL OUT, SPINE/HIP" },
        { "Y + DIR", "FLIP IN THE AIR" },
        { "A + DIR", "GRAB, HOLD A" },
        { "X + DIR", "GRIND OR LIP" },
        { "UP, DOWN", "MANUAL (SLOWS A LITTLE)" },
        { "TOUCH", "3 SPECIALS BY HEIGHT" },
        { "TRICKS", "ALL 107 MOVES" },
        { "LAND 180 / NOLLIE", "SWITCH: +10% POINTS" },
    }, 13 },
    { "FLIP TRICKS (DIR + Y)", "TAP Y AGAIN QUICKLY: DOUBLE OR TRIPLE", {
        { "LEFT + Y", "KICKFLIP" },
        { "RIGHT + Y", "HEELFLIP" },
        { "UP + Y", "IMPOSSIBLE" },
        { "DOWN + Y", "POP SHOVE-IT" },
        { "UP + LEFT + Y", "HARDFLIP" },
        { "UP + RIGHT + Y", "INWARD HEELFLIP" },
        { "DOWN + LEFT + Y", "VARIAL KICKFLIP" },
        { "DOWN + RIGHT + Y", "VARIAL HEELFLIP" },
        { "Y, Y + DIR", "DOUBLE FLIP" },
        { "Y, Y, Y + DIR", "TRIPLE FLIP" },
        { "Y ALONE", "KICKFLIP" },
    }, 11 },
    { "GRAB TRICKS (DIR + A)", "A GRAB SCORES WHILE YOU HOLD IT", {
        { "LEFT + A", "MELON" },
        { "RIGHT + A", "METHOD" },
        { "UP + A", "NOSEGRAB" },
        { "DOWN + A", "TAILGRAB" },
        { "UP + LEFT + A", "CROSSBONE" },
        { "UP + RIGHT + A", "MUTE" },
        { "DOWN + LEFT + A", "BENIHANA" },
        { "DOWN + RIGHT + A", "JAPAN AIR" },
        { "A ALONE OR HELD", "INDY" },
    }, 9 },
    { "GRIND TRICKS (DIR + X)", "SIDE IS LEFT OR RIGHT", {
        { "X, PARALLEL", "50-50" },
        { "X, ACROSS", "BOARDSLIDE" },
        { "UP + X", "NOSEGRIND" },
        { "DOWN + X", "5-0" },
        { "LEFT + X", "NOSESLIDE" },
        { "RIGHT + X", "TAILSLIDE" },
        { "UP + LEFT + X", "CROOKED GRIND" },
        { "UP + RIGHT + X", "OVERCROOK" },
        { "DOWN + LEFT + X", "FEEBLE GRIND" },
        { "DOWN + RIGHT + X", "SMITH GRIND" },
        { "X OR A TWICE", "NEXT GRIND: LIPSLIDE," },
        { "ON THE RAIL", "HURRICANE, DARKSLIDE" },
        { "Y ON THE RAIL", "FLIP OUT, KEEP LINE" },
    }, 13 },
    { "LIP TRICKS (TOP + X)", "HOLD X AT THE LIP TO GRIND IT", {
        { "X", "AXLE STALL" },
        { "UP + X", "NOSE STALL" },
        { "DOWN + X", "DISASTER" },
        { "LEFT + X", "INVERT" },
        { "RIGHT + X", "BLUNTSLIDE / NOSEBLUNT" },
        { "X OR A TWICE", "ROCK TO FAKIE, THEN" },
        { "AT THE LIP", "NEXT LIP TRICK" },
        { "A IN A STALL", "HANDPLANT" },
        { "B IN A STALL", "DROP IN" },
        { "LEFT / RIGHT", "HOLD THE BALANCE" },
    }, 10 },
    { "MANUALS, FLATLAND & WALL", "MANUALS AND RAILS SLOW YOU A LITTLE", {
        { "UP, DOWN", "MANUAL (SLOWS A LITTLE)" },
        { "DOWN, UP", "NOSE MANUAL" },
        { "X, X IN MANUAL", "POGO" },
        { "A, A IN MANUAL", "HANDSTAND" },
        { "Y, Y IN MANUAL", "CASPER" },
        { "Y + X IN MANUAL", "TRUCK STAND" },
        { "X + A IN MANUAL", "SWITCH FOOT POGO" },
        { "R", "REVERT, LEVEL OUT, SPINE/HIP" },
        { "UP, RELEASE B", "NO COMPLY" },
        { "UP, UP, RELEASE B", "BONELESS" },
        { "HOLD X AT WALL", "WALL RIDE" },
        { "B ON THE WALL", "WALLIE" },
        { "B INTO A WALL", "WALL PLANT" },
    }, 13 },
    { "LANDINGS & BAILS", "FOUR LANDING CLIPS; BAIL: TUMBLE, LIE, GET UP", {
        { "SMALL AIR", "LAND: A SHORT DIP" },
        { "BIG AIR", "HIGH LANDING: DEEPEST, LONGEST" },
        { "B HELD IN AIR", "CROUCHED LANDING: STAYS LOW" },
        { "OUT OF A MANUAL", "LANDMANUAL: NOSE STAYS UP" },
        { "CROOKED OR EARLY", "BAIL: TUMBLE, LIE, GET UP" },
        { "AFTER A BAIL", "THE BODY LIES ON THE SURFACE" },
    }, 6 },
    { "SPECIALS (GOLD BAR FULL)", "PRESS THE DIRECTIONS, THEN THE KEY", {
        { "RIGHT, DOWN + A", "THE 900" },
        { "UP, DOWN + Y", "DOUBLE KICKFLIP INDY" },
        { "DOWN, RIGHT + X", "5-0 OVERTURN" },
        { "UP, DOWN + X", "1-2-3-4 MANUAL" },
        { "DOWN, UP + A", "SOPRANO AIR" },
        { "LEFT, RIGHT + X", "BADA BING SLIDE" },
    }, 6 },
};
static void tricks_screen(void)
{
    int page = 0, tpage = 0, tsel = 0;
    sfx_stop_loop();
    for (;;) {
        u16 *real = fb; fb = ui_back;
        for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(3, 2 + y / 48, 6 + y / 24));
        fill_rect(fb, 0, 0, 256, 22, RGB15(18, 6, 26)); fill_rect(fb, 0, 22, 256, 24, RGB15(8, 28, 12));
        draw_text_c(fb, font_big_bin, 128, 2, "MOVE LIST", RGB15(31, 31, 31));
        { char pg[12]; sprintf(pg, "%d/%d", page + 1, NMOVE); draw_text(fb, font_ui_bin, 220, 7, pg, RGB15(31, 24, 8)); }
        fill_rect(fb, 0, 26, 256, 36, RGB15(9, 12, 26));
        if (page == NMOVE) {                                       /* the move book: all 107 tricks from the shared table */
            draw_text(fb, font_ui_bin, 4, 25, "MOVE BOOK: 107 TRICKS, 8 TYPES", RGB15(12, 31, 14));
            { char pg[16]; sprintf(pg, "%d/%d", tpage + 1, (TRICK_COUNT + 11) / 12); draw_text(fb, font_ui_bin, 220, 7, pg, RGB15(31, 24, 8)); }
            int first = tpage * 12, np = TRICK_COUNT - first; if (np > 12) np = 12;   /* 12 a page: 6 rows x 2 columns, 15 px a row, two text lines */
            if (tsel >= np) tsel = np - 1; if (tsel < 0) tsel = 0;
            for (int i = 0; i < np; i++) {
                const Trick *t = &TRICKS[first + i];
                int col = i / 6, row = i % 6, x = 4 + col * 126, y = 38 + row * 15;
                char l[40]; strcpy(l, t->name); fitw(l, 118, font_ui_bin);
                draw_text(fb, font_ui_bin, x, y, l, i == tsel ? RGB15(31, 31, 20) : RGB15(24, 25, 31));
                char l2[24]; sprintf(l2, "%d %s", t->pts, t->key); draw_text(fb, font_ui_bin, x + 2, y + 7, l2, i == tsel ? RGB15(31, 24, 8) : RGB15(18, 19, 24));   /* the button for this row, always on screen */
            }
            { const Trick *s = &TRICKS[first + tsel]; char hl[64]; sprintf(hl, "%s: %s", type_name(s->type), s->how); fitw(hl, 248, font_ui_bin);
              draw_text(fb, font_ui_bin, 4, 142, hl, RGB15(12, 31, 14)); }
            draw_text_c(fb, font_ui_bin, 128, 152, "UP/DOWN: TRICK  LEFT/RIGHT: PAGES  B: BACK", RGB15(18, 19, 24));
        } else {
        const MovePage *P = &MOVE_PAGES[page];
        draw_text(fb, font_ui_bin, 4, 29, P->title, RGB15(12, 31, 14));
        draw_text_c(fb, font_ui_bin, 128, 158, P->note, RGB15(18, 19, 24));
        if (page == 0) {                                          /* controls: one line a move, key left of its meaning */
            for (int i = 0; i < P->n && i < 13; i++) {
                int y = 38 + i * 9;
                draw_text(fb, font_ui_bin, 4, y, P->row[i][0], RGB15(31, 24, 8));
                char l[48]; strcpy(l, P->row[i][1]); fitw(l, 180, font_ui_bin); draw_text(fb, font_ui_bin, 72, y, l, RGB15(24, 25, 31));
            }
        } else {
        int coln = (P->n + 1) / 2;                                 /* two columns: key on top, the move under it */
        for (int i = 0; i < P->n; i++) {
            int col = i / coln, row = i % coln, x = 4 + col * 126, y = 40 + row * 14;
            draw_text(fb, font_ui_bin, x, y, P->row[i][0], RGB15(31, 24, 8));
            char l[40]; strcpy(l, P->row[i][1]); fitw(l, 118, font_ui_bin); draw_text(fb, font_ui_bin, x + 2, y + 7, l, RGB15(24, 25, 31));
        }
        }
        }
        hud_btn(fb, 4, 164, 60, 186, "<", RGB15(10, 22, 31), RGB15(20, 26, 31));
        hud_btn(fb, 64, 164, 192, 186, "BACK TO THE RUN", RGB15(10, 31, 12), RGB15(20, 31, 22));
        hud_btn(fb, 196, 164, 252, 186, ">", RGB15(10, 22, 31), RGB15(20, 26, 31));
        fb = real; ui_flip(fb);
        for (int f = 0; f < 6; f++) {
            skate_draw(); swiWaitForVBlank(); input_scan(); u32 kd = keys_down();
            if (kd & (KEY_B | KEY_START)) return;
            if (page == NMOVE && (kd & (KEY_UP | KEY_DOWN))) tsel = (tsel + ((kd & KEY_UP) ? 11 : 1)) % 12;
            if (kd & (KEY_LEFT | KEY_L)) { if (page == NMOVE) { if (tpage) tpage--; else page = NMOVE - 1; tsel = 0; } else page = (page + NMOVE) % (NMOVE + 1); }
            if (kd & (KEY_RIGHT | KEY_R)) { if (page == NMOVE) { if (tpage + 1 < (TRICK_COUNT + 11) / 12) tpage++; else { page = 0; tpage = 0; } tsel = 0; } else page = (page + 1) % (NMOVE + 1); }
            if (kd & KEY_TOUCH) { touchPosition tp; touch_get(&tp);
                if (tp.py >= 164 && tp.py <= 186) {
                    if (tp.px <= 60) page = (page + NMOVE - 1) % NMOVE;
                    else if (tp.px >= 196) page = (page + 1) % NMOVE;
                    else if (tp.px >= 64 && tp.px <= 192) return;
                } }
        }
    }
}

/* `body` is the pelvis height as a fraction of the skater's full height. It was one constant 0.52 for every
 * grab, which put the hips at half height with 70 to 100 degree hips: every grab read as a squat, and METHOD
 * read as sitting on a toilet. A grab is a reach, not a crouch, so each row carries its own body height. */
/* The 29 grabs of the move book, in table order. The name and points come from trick_nth(TT_GRAB, i); this table
 * only says how the body looks. Each row was tuned from the nearest of the old 13 poses (lift, body pitch, board
 * yaw, shoulder, roll, torso, hip, pelvis height), so no two grabs share a look. */
typedef struct { int hand; float lift, pitch, byaw, sh, roll, torso, hipB, hipF, body; } Grab;
static const Grab GRABS[29] = {
    { 0, 0.26f, 6, 0, 100, 10, 38, 70, 80, 0.62f },      /* INDY: trailing hand, toe edge between the feet */
    { 1, 0.24f, 0, 12, 92, 30, 30, 85, 65, 0.68f },      /* MELON: front hand, knee tucked */
    { 1, 0.30f, 28, 0, 112, 6, 34, 60, 90, 0.66f },      /* NOSE GRAB: toes over the nose */
    { 0, 0.30f, -28, 0, 112, 6, 34, 90, 60, 0.66f },     /* TAIL GRAB: heel over the tail */
    { 0, 0.26f, 8, -14, 104, 28, 42, 72, 88, 0.64f },    /* STALEFISH: rear hand, board turned away */
    { 1, 0.26f, 10, 0, 96, 20, 32, 78, 84, 0.68f },      /* MUTE: front hand on the toe edge */
    { 0, 0.24f, 22, -14, 96, 8, -10, -24, -18, 0.86f },  /* METHOD: tall body, back arched, legs swept back */
    { 0, 0.32f, 20, 0, 80, 40, -10, 90, 100, 0.66f },    /* JAPAN AIR: rear hand under, board tweaked up */
    { 1, 0.34f, 0, 0, 140, 8, 20, 40, 40, 0.74f },       /* CHRIST AIR: both arms out, body straight */
    { 0, 0.30f, 14, -8, 88, 26, 34, 70, 92, 0.66f },     /* BENIHANA: board out behind, front foot on the nose */
    { 1, 0.30f, 20, 10, 90, 24, 36, 96, 60, 0.58f },     /* CROSSBONE: legs crossed behind */
    { 1, 0.30f, -10, 0, 100, 30, 26, 60, 100, 0.72f },   /* ROCKET AIR: nose up, rear foot on the tail */
    { 0, 0.20f, -40, 90, 70, 20, 30, 100, 100, 0.50f },  /* COFFIN: lying across the board */
    { 1, 0.28f, 6, 20, 96, 18, 30, 80, 80, 0.66f },      /* SEATBELT AIR: front hand round the waist */
    { 0, 0.32f, 10, 0, 150, 10, 20, 50, 60, 0.70f },     /* AIRWALK: legs off, board hanging */
    { 0, 0.24f, 18, 0, 120, 16, 34, 88, 70, 0.60f },     /* SACKTAP: knees tucked, hand between them */
    { 1, 0.18f, 0, 0, 60, 40, -20, 110, 110, 0.46f },    /* CANNONBALL: balled up */
    { 1, 0.28f, -6, 20, 110, 10, 24, 70, 90, 0.72f },    /* MADONNA: front hand, body twisted out */
    { 0, 0.26f, 8, 30, 96, 14, 30, 84, 76, 0.64f },      /* JUDO: airwalk with the board turned */
    { 1, 0.26f, 12, 40, 100, 18, 34, 80, 80, 0.62f },    /* WRAP AROUND: arm round the outside of the board */
    { 1, 0.30f, 20, 0, 120, 8, 18, 50, 90, 0.70f },      /* OLLIE NORTH: front foot off, board nose up */
    { 0, 0.22f, 10, 0, 130, 6, 26, 100, 80, 0.56f },     /* FINGERFLIP: down on one knee, hand on the nose */
    { 0, 0.26f, 20, 60, 110, 20, 30, 90, 90, 0.60f },    /* 360 SAL FLIP: board whipping round */
    { 1, 0.24f, 0, 10, 96, 22, 30, 80, 80, 0.64f },      /* SOUL: front hand, knees bent */
    { 0, 0.30f, 16, 0, 110, 12, 32, 84, 84, 0.62f },     /* ROAST BEEF: rear hand between the feet */
    { 1, 0.26f, -6, 0, 140, 6, 18, 60, 60, 0.68f },      /* STINKBUG: both arms out, back flat */
    { 0, 0.30f, -30, 10, 112, 6, 34, 90, 60, 0.66f },    /* TAILWHIP GRAB: tail, board turned */
    { 0, 0.24f, 32, 0, 120, 6, 30, 70, 70, 0.60f },      /* NOSEBONE: nose, back leg kicked out */
    { 1, 0.26f, -14, 0, 96, 18, 34, 76, 88, 0.66f },     /* CRAIL: front hand on the tail edge */
};
/* The pad gives 0..8 directions (dirn) and L/R as a modifier; A twice is 27 and A twice + DOWN is 28. */
static int grab_code(int dirx, int diry, u32 kh)
{
    int dn = dirn(dirx, diry), mod = (kh & KEY_L) ? 1 : (kh & KEY_R) ? 2 : 0;
    return dn * 3 + mod;
}

static void draw_board(float lift)
{
    glPushMatrix();
    glTranslatef(0, lift * SC, 0);
    glRotateY(bc[1]); glRotateX(bc[0] + board_pitch_extra); glRotateZ(bc[2]);
    box(-0.12f, -0.02f, -0.36f, 0.12f, 0.02f, 0.36f, 200, 60, 160);                 // deck
    box(-0.12f, 0.02f, -0.36f, 0.12f, 0.025f, 0.36f, 24, 24, 28);                   // grip tape
    glPushMatrix(); glTranslatef(0, 0, 0.36f * SC); glRotateX(-18);                 // kicktails
    box(-0.11f, -0.02f, 0, 0.11f, 0.02f, 0.12f, 200, 60, 160); box(-0.11f, 0.02f, 0, 0.11f, 0.025f, 0.12f, 24, 24, 28); glPopMatrix(1);
    glPushMatrix(); glTranslatef(0, 0, -0.36f * SC); glRotateX(18);
    box(-0.11f, -0.02f, -0.12f, 0.11f, 0.02f, 0, 200, 60, 160); box(-0.11f, 0.02f, -0.12f, 0.11f, 0.025f, 0, 24, 24, 28); glPopMatrix(1);
    for (int t = -1; t <= 1; t += 2) {
        box(-0.03f, -0.06f, t * 0.26f - 0.03f, 0.03f, -0.02f, t * 0.26f + 0.03f, 170, 174, 184);   // truck
        box(-0.13f, -0.07f, t * 0.26f - 0.015f, 0.13f, -0.05f, t * 0.26f + 0.015f, 170, 174, 184);  // axle
        box(-0.16f, -0.1f, t * 0.26f - 0.035f, -0.11f, -0.03f, t * 0.26f + 0.035f, 245, 240, 220);  // wheels
        box(0.11f, -0.1f, t * 0.26f - 0.035f, 0.16f, -0.03f, t * 0.26f + 0.035f, 245, 240, 220);
    }
    glPopMatrix(1);
}

// Legs solved so both soles are on the deck: pelvis height ph above the sole, hip angles per leg, knee computed.
static void solve_legs(Pose *p, float h, float ph, float hipB, float hipF, float spread, float soleY)
{
    float cs = cosf(spread / DEG);
    for (int i = 0; i < 2; i++) {
        float hip = i ? hipF : hipB;
        float c = (ph / h / cs - 0.08f - 0.44f * cosf(hip / DEG)) / 0.50f;
        if (c > 1) c = 1; if (c < -1) c = -1;
        p->hip[i] = hip; p->kn[i] = hip + acosf(c) * DEG; p->hroll[i] = spread;
    }
    p->py = soleY + ph - MAT_Y - 1.02f * h;
}

/* The follow camera used to sit inside the planters and the hedge beside them, and then outside the park altogether,
 * which is why riding into that planter left the screen on a wall of green and then on nothing but sky. */
static int cam_hit(float x, float y, float z)
{
    if (is_mall) {   /* stay inside the building: the corridor is narrower than the food court */
        if (z < -31.2f || z > 25.4f) return 1;
        if (z < -19.0f ? (x < -25.0f || x > 25.0f) : (x < -14.2f || x > 14.2f)) return 1;
        return 0;
    }
    for (int i = 0; i < 3; i++) {
        float px = (-12.0f + i * 12.0f) * KX, pz = 9.5f * KZ;
        if (x > px - 1.05f && x < px + 1.05f && z > pz - 1.05f && z < pz + 1.05f && y < 1.05f) return 1;   /* planter box */
    }
    {   /* the level's landmark building: keep the follow camera outside it (it used to drive straight into the wall and fill the screen white) */
        float dx = x - lmx, dz = z - lmz, u = dx * lux + dz * luz, v = dx * lvx + dz * lvz;
        if (fabsf(u) < 4.9f * lm_su + 0.4f && v > -0.7f * lm_su - 0.4f && v < 2.5f * lm_su + 0.4f && y < 7.0f * lm_sh) return 1;
    }
    return 0;
}
/* ---- the Bada Bing girls: four curvy dancers in bikinis. One chases the player (Blinky), the other
 * three follow the dancer before them (Pinky, Inky, Clyde), like the Pac-Man ghosts. They walk at human
 * speed on the ground, stop to dance when close, and never fly or pop around the park. Touching one is a bail. ---- */
static float cam_x, cam_z, cam_fx, cam_fz;   /* camera position and forward, for the background NPC visibility test */
static int npc_vis(float x, float z, float maxd)
{
    float dx = x - cam_x, dz = z - cam_z, d = dx * cam_fx + dz * cam_fz;
    if (d < -1.2f || d > maxd) return 0;
    float lat = dx * cam_fz - dz * cam_fx; if (lat < 0) lat = -lat;
    return lat < d * 0.72f + 1.2f;
}
#define DANCER_N 4
static Look walker_look[DANCER_N];
static void make_walkers(void)
{
    static const u16 bik[DANCER_N] = { RGB15(31, 6, 16), RGB15(4, 24, 31), RGB15(31, 24, 3), RGB15(20, 6, 31) };
    static const u16 skn[DANCER_N] = { RGB15(29, 22, 18), RGB15(24, 17, 11), RGB15(30, 25, 20), RGB15(21, 14, 9) };
    static const u16 hr[DANCER_N] = { RGB15(29, 24, 8), RGB15(5, 3, 3), RGB15(18, 8, 4), RGB15(4, 3, 3) };
    static const float bld[DANCER_N] = { 1.24f, 1.28f, 1.22f, 1.26f };   /* Ronda's curvy ICW female-wrestler build */
    static const float hgt[DANCER_N] = { 0.93f, 0.95f, 0.92f, 0.94f };
    static const u8 hs[DANCER_N] = { HAIR_CURLY, HAIR_LONG, HAIR_PONY, HAIR_BUN };
    for (int i = 0; i < DANCER_N; i++) {
        Look *d = &walker_look[i]; npc_look(d, 1, 1, 2, 2, 1, 0, 0, 0, 0, hgt[i], bld[i]);
        d->top = d->pants = d->accent = bik[i]; d->skin = skn[i]; d->boots = skn[i]; d->hair = d->hair2 = hr[i]; d->hairstyle = hs[i];
        d->goatee = 0; d->fem = 1; d->sleeveless = 1; d->bikini = 1; build_look_npc(d);
    }
}
typedef struct { float x, z, yaw, speed, ph, avoid; int avoid_dir; } Dancer;
static Dancer DN[DANCER_N];
static float dancer_ground(float x, float z)
{
    float gx, gz, g = surf(x, z, &gx, &gz);
    return g < 0 ? 0 : g;
}
static void walkers_reset(void)
{
    static const float ix[DANCER_N] = { -12.6f, -9.8f, 12.6f, 9.8f };
    static const float iz[DANCER_N] = { 0.6f, 2.2f, 0.6f, -1.2f };
    for (int k = 0; k < DANCER_N; k++) { DN[k].x = ix[k]; DN[k].z = iz[k]; DN[k].yaw = 0; DN[k].speed = 0; DN[k].ph = k * 1.7f; DN[k].avoid = 0; DN[k].avoid_dir = 1; }
}
static void walkers_tick(void)
{
    for (int k = 0; k < DANCER_N; k++) {
        Dancer *d = &DN[k];
        float tx, tz;
        if (k == 0) {                                         /* Blinky: the only one that chases the player */
            float fx = sinf(yaw / DEG), fz = cosf(yaw / DEG);
            tx = sx + fz * 2.4f; tz = sz - fx * 2.4f;          /* follow at the player's right side, so she does not block the camera */
        } else {
            Dancer *l = &DN[k - 1];                           /* Pinky, Inky, Clyde: each follows the ghost before it */
            float fx = sinf(l->yaw / DEG), fz = cosf(l->yaw / DEG);
            float side = (k & 1) ? 0.45f : -0.45f;
            tx = l->x - fx * 1.35f + fz * side; tz = l->z - fz * 1.35f - fx * side;
        }
        float dx = tx - d->x, dz = tz - d->z, dist = sqrtf(dx * dx + dz * dz);
        float stop = k == 0 ? 0.45f : 0.35f;
        float want = dist > stop ? (k == 0 ? 0.032f : 0.030f) : 0;   /* about 1.9 m/s: a human walk, not a fly */
        d->speed += (want - d->speed) * 0.08f;
        if (d->speed < 0.0005f) d->speed = 0;
        float dyaw = (d->speed > 0.004f && dist > 0.05f) ? atan2f(dx, dz) * DEG : atan2f(sx - d->x, sz - d->z) * DEG;
        if (d->avoid > 0) { dyaw += d->avoid_dir * 80.0f; d->avoid -= 1; }
        float diff = dyaw - d->yaw; while (diff > 180) diff -= 360; while (diff < -180) diff += 360;
        if (diff > 5) diff = 5; if (diff < -5) diff = -5;
        d->yaw += diff;
        while (d->yaw > 180) d->yaw -= 360; while (d->yaw < -180) d->yaw += 360;
        if (d->speed > 0) {
            float limx = AX - 4.0f, limz = AZ - 6.0f, gy = dancer_ground(d->x, d->z);
            float nx = d->x + sinf(d->yaw / DEG) * d->speed, nz = d->z + cosf(d->yaw / DEG) * d->speed;
            if (nx < -limx) nx = -limx; if (nx > limx) nx = limx;
            if (nz < -limz) nz = -limz; if (nz > limz) nz = limz;
            float ny = dancer_ground(nx, nz);
            if (ny - gy < 0.08f && gy - ny < 0.25f) { d->x = nx; d->z = nz; }   /* walk on gentle ramps, never up a wall or block */
            else {
                int side = 0;                                      /* blocked: try left, then right, and arc around it */
                for (int s = 1; s >= -1 && !side; s -= 2) {
                    float ty = d->yaw + s * 60.0f, tx2 = d->x + sinf(ty / DEG) * d->speed, tz2 = d->z + cosf(ty / DEG) * d->speed;
                    if (tx2 < -limx) tx2 = -limx; if (tx2 > limx) tx2 = limx;
                    if (tz2 < -limz) tz2 = -limz; if (tz2 > limz) tz2 = limz;
                    float ty2 = dancer_ground(tx2, tz2);
                    if (ty2 - gy < 0.08f && gy - ty2 < 0.25f) { side = s; d->x = tx2; d->z = tz2; }
                }
                if (side) { d->avoid = 28; d->avoid_dir = side; }
                else d->speed *= 0.5f;
            }
        }
        d->ph += 0.10f + d->speed * 2.5f;                     /* human walk cadence: about one full step cycle a second */
        if (!bail_t) {
            float gy = dancer_ground(d->x, d->z), pdx = d->x - sx, pdz = d->z - sz;
            if (pdx * pdx + pdz * pdz < 0.5f && fabsf(sy - gy) < 1.8f) { add_misc(23); bank(); bail(); say("WATCH THE LADIES!"); }   /* PED KNOCKDOWN */
        }
    }
}
static void dancer_walk_pose(int i, Pose *p)
{
    memset(p, 0, sizeof *p);
    float h = walker_look[i].height, a = DN[i].ph, sw = sinf(a);
    p->torso = 3; p->hipy = 10 * sw; p->twist = -8 * sw; p->bank = 4 * sinf(a * 0.5f);
    p->sh[0] = 26 * sw; p->sh[1] = -26 * sw; p->roll[0] = p->roll[1] = 10; p->el[0] = p->el[1] = 18;
    solve_legs(p, h, 0.985f * h, 24 * sw, -24 * sw, 5, 0);
    p->py += 0.02f * fabsf(sinf(a));
}
static int dancer_move(int i, float *k)
{
    float ft = (float)frame;
    *k = fmodf(ft, 110.0f) / 110.0f;
    return ((int)(ft / 110.0f) + i) % 6;
}
static void dancer_move_pose(int m, float k, float h, Pose *p)
{
    memset(p, 0, sizeof *p);
    float s = sinf(k * 12.5664f), c = cosf(k * 12.5664f);
    switch (m) {
    case 0:   /* slow sway: weight rolls hip to hip, arms up in her hair */
        p->torso = 6 + 5 * s; p->head = -6; p->twist = 16 * s; p->hipy = 14 * s; p->bank = 5 * s;
        p->sh[0] = 150 + 16 * s; p->sh[1] = 150 - 16 * s; p->el[0] = p->el[1] = 58; p->roll[0] = p->roll[1] = 24;
        solve_legs(p, h, 0.985f * h - 0.03f * fabsf(s), 10 + 18 * s, 10 - 18 * s, 6, 0);
        break;
    case 1:   /* look back: back to the room, one hand at her hip, one in her hair */
        p->torso = -6 + 4 * s; p->head = -14 - 6 * s; p->twist = -20 + 10 * s; p->hipy = 8 * s;
        p->sh[0] = 26 + 8 * s; p->sh[1] = 150 + 10 * s; p->roll[0] = 46; p->roll[1] = 20; p->el[0] = 96; p->el[1] = 70;
        solve_legs(p, h, 0.985f * h, 12 + 10 * s, 12 - 10 * s, 6, 0);
        break;
    case 2:   /* chair dip: knees bend, she leans back and sweeps the floor */
        p->torso = -26 - 6 * c; p->head = 10; p->bank = 7 * s; p->twist = 10 * s;
        p->sh[0] = 62 + 14 * s; p->sh[1] = 62 - 14 * s; p->roll[0] = p->roll[1] = 56; p->el[0] = p->el[1] = 24;
        solve_legs(p, h, 0.80f * h - 0.04f * c, 34 + 8 * s, 34 - 8 * s, 8, 0);
        break;
    case 3:   /* close sway: she is right in front of you, hands at your shoulders */
        p->torso = 12 + 4 * s; p->head = -6; p->twist = 10 * s; p->hipy = 10 * s;
        p->sh[0] = 80 + 8 * s; p->sh[1] = 80 - 8 * s; p->el[0] = p->el[1] = 30; p->roll[0] = p->roll[1] = 26;
        solve_legs(p, h, 0.985f * h - 0.02f * fabsf(s), 10 + 14 * s, 10 - 14 * s, 6, 0);
        break;
    case 4:   /* spin: arms out, around on her heel and back to face you */
        p->torso = 4; p->head = -4; p->bank = 4 * s;
        p->sh[0] = 88 + 8 * s; p->sh[1] = 88 - 8 * s; p->roll[0] = p->roll[1] = 74; p->el[0] = p->el[1] = 14;
        solve_legs(p, h, 0.985f * h - 0.03f * fabsf(s), 8 + 10 * s, 8 - 10 * s, 6, 0);
        break;
    default:  /* final dip: one arm high, one out, the last pose of the song */
        p->torso = -30 + 6 * (1 - k); p->head = 12; p->bank = -8;
        p->sh[0] = 132 + 8 * s; p->sh[1] = 70 - 6 * s; p->roll[0] = 30; p->roll[1] = 58; p->el[0] = 64; p->el[1] = 28;
        solve_legs(p, h, 0.86f * h - 0.14f * k * h, 20, 34, 8, 0);
        break;
    }
}
static void dancer_dance_pose(int i, Pose *p)
{
    float k; int m = dancer_move(i, &k); Pose a, b;
    dancer_move_pose(m, k, walker_look[i].height, &a);
    if (k < 0.15f) {
        dancer_move_pose((m + 5) % 6, 1.0f, walker_look[i].height, &b);
        pose_lerp(p, &b, &a, k / 0.15f);
    } else *p = a;
}
static void walkers_draw(void)
{
    for (int k = 0; k < DANCER_N; k++) {
        Dancer *d = &DN[k]; Pose p;
        if (!npc_vis(d->x, d->z, 28.0f)) continue;
        float b = d->speed / 0.032f; if (b > 1) b = 1; if (b < 0) b = 0;
        if (b > 0.999f) dancer_walk_pose(k, &p);
        else if (b < 0.001f) dancer_dance_pose(k, &p);
        else { Pose pw, pd; dancer_walk_pose(k, &pw); dancer_dance_pose(k, &pd); pose_lerp(&p, &pd, &pw, b); }
        float yaw_ = d->yaw, kk; int m = dancer_move(k, &kk);
        if (m == 4) yaw_ += (1.0f - b) * 360.0f * (kk * kk * (3.0f - 2.0f * kk));
        float gy = dancer_ground(d->x, d->z);
        glPushMatrix(); glTranslatef(d->x * SC, gy * SC, d->z * SC);
        draw_wrestler(&walker_look[k], 0, 0, yaw_, &p, 20 + k);
        glPopMatrix(1);
    }
}
/* ---- mall: escalator steps and fountain spray move every frame, so they are drawn live, not baked into the park list ---- */
/* ---- mall security: three guards patrol the concourse, the food court and the upper balcony in navy uniforms; a hip-check from one is a bail ---- */
static Look guard_look[3];
typedef struct { float x0, z0, x1, z1, y, x, z, yaw, dir, ph; } Guard;
static Guard GD[3] = {
    { -7.0f, -9.0f, 7.0f, -9.0f, 0, -7.0f, -9.0f, 90, 1, 0 },
    { 10.0f, -22.5f, -10.0f, -22.5f, 0, 10.0f, -22.5f, -90, 1, 2 },
    { 11.6f, -16.0f, 11.6f, 9.0f, 3.2f, 11.6f, -16.0f, 0, 1, 4 }
};
static void make_guards(void)
{
    for (int i = 0; i < 3; i++) {
        Look *d = &guard_look[i]; npc_look(d, 0, i, 2, 2, 1, 0, 0, 0, 0, 1.0f + 0.03f * i, 1.25f);
        d->top = RGB15(4, 7, 16); d->pants = RGB15(3, 4, 10); d->boots = RGB15(3, 3, 4); d->accent = RGB15(31, 26, 6);
        d->hair = d->hair2 = RGB15(5, 4, 3); d->hairstyle = HAIR_SHORT; d->goatee = 0; d->fem = 0; d->bikini = 0; build_look_npc(d);
    }
}
static void guards_tick(void)
{
    for (int k = 0; k < 3; k++) {
        Guard *g = &GD[k]; g->ph += 0.28f;
        float tx = g->dir > 0 ? g->x1 : g->x0, tz = g->dir > 0 ? g->z1 : g->z0;
        float dx = tx - g->x, dz = tz - g->z, dl = sqrtf(dx * dx + dz * dz);
        if (dl < 0.06f) { g->dir = -g->dir; tx = g->dir > 0 ? g->x1 : g->x0; tz = g->dir > 0 ? g->z1 : g->z0; dx = tx - g->x; dz = tz - g->z; dl = sqrtf(dx * dx + dz * dz); }
        if (dl > 0.001f) { g->x += dx / dl * 0.06f; g->z += dz / dl * 0.06f; g->yaw = atan2f(dx, dz) * DEG; }
        float px = g->x - sx, pz = g->z - sz;
        if (!bail_t && px * px + pz * pz < 0.6f && fabsf(sy - g->y) < 1.6f) { bail(); say("SECURITY!"); }
    }
}
static void guards_draw(void)
{
    for (int k = 0; k < 3; k++) {
        const Guard *g = &GD[k]; Pose p; memset(&p, 0, sizeof p); float h = guard_look[k].height, sw = sinf(g->ph);
        if (!npc_vis(g->x, g->z, 26.0f)) continue;
        p.torso = 2; p.hipy = 6 * sw; p.twist = -6 * sw; p.sh[0] = 24 * sw; p.sh[1] = -24 * sw; p.roll[0] = p.roll[1] = 8; p.el[0] = p.el[1] = 14;
        solve_legs(&p, h, 0.985f * h, 22 * sw, -22 * sw, 5, 0); p.py += 0.02f * fabsf(sinf(g->ph));
        glPushMatrix(); glTranslatef(g->x * SC, g->y * SC, g->z * SC);
        draw_wrestler(&guard_look[k], 0, 0, g->yaw, &p, 30 + k);
        glPopMatrix(1);
    }
}
/* ---- mall shoppers: the four Bada Bing dancer looks (walker_look) out walking as shoppers along the storefronts, the upper balcony and the food court ---- */
#define SHOPPER_N 4
typedef struct { float x0, z0, x1, z1, y, x, z, yaw, dir, speed, ph; } Shopper;
static Shopper SH[SHOPPER_N];
static void shoppers_reset(void)
{
    static const float sx0[SHOPPER_N] = { -11.8f, 11.8f, -11.6f, -20.0f };
    static const float sz0[SHOPPER_N] = { 10.0f, -16.5f, 10.0f, -20.5f };
    static const float ex[SHOPPER_N] = { -11.8f, 11.8f, -11.6f, 20.0f };
    static const float ez[SHOPPER_N] = { -17.0f, 10.5f, -16.0f, -20.5f };
    static const float sy_[SHOPPER_N] = { 0, 0, 3.2f, 0 };
    static const float sp[SHOPPER_N] = { 0.022f, 0.021f, 0.019f, 0.020f };
    for (int k = 0; k < SHOPPER_N; k++) {
        SH[k] = (Shopper){ sx0[k], sz0[k], ex[k], ez[k], sy_[k], sx0[k], sz0[k], 0, 1, sp[k], k * 1.6f };
        SH[k].yaw = atan2f(ex[k] - sx0[k], ez[k] - sz0[k]) * DEG;
    }
}
static void shoppers_tick(void)
{
    for (int k = 0; k < SHOPPER_N; k++) {
        Shopper *s = &SH[k];
        float tx = s->dir > 0 ? s->x1 : s->x0, tz = s->dir > 0 ? s->z1 : s->z0;
        float dx = tx - s->x, dz = tz - s->z, dl = sqrtf(dx * dx + dz * dz);
        if (dl < 0.08f) {
            s->dir = -s->dir; tx = s->dir > 0 ? s->x1 : s->x0; tz = s->dir > 0 ? s->z1 : s->z0;
            dx = tx - s->x; dz = tz - s->z; dl = sqrtf(dx * dx + dz * dz);
        }
        if (dl > 0.001f) {
            float st = s->speed < dl ? s->speed : dl;
            s->x += dx / dl * st; s->z += dz / dl * st;
            s->yaw = atan2f(dx, dz) * DEG;
        }
        s->ph += 0.10f + s->speed * 2.2f;
    }
}
static void shoppers_draw(void)
{
    int sv = wr_lod; wr_lod = 1;
    for (int k = 0; k < SHOPPER_N; k++) {
        const Shopper *s = &SH[k]; Pose p; memset(&p, 0, sizeof p);
        if (!npc_vis(s->x, s->z, 26.0f)) continue;
        float h = walker_look[k].height, sw = sinf(s->ph);
        p.torso = 3; p.hipy = 9 * sw; p.twist = -7 * sw; p.sh[0] = 22 * sw; p.sh[1] = -22 * sw; p.roll[0] = p.roll[1] = 9; p.el[0] = p.el[1] = 16;
        solve_legs(&p, h, 0.985f * h, 22 * sw, -22 * sw, 5, 0); p.py += 0.02f * fabsf(sinf(s->ph));
        glPushMatrix(); glTranslatef(s->x * SC, s->y * SC, s->z * SC);
        draw_wrestler(&walker_look[k], 0, 0, s->yaw, &p, 40 + k);
        glPopMatrix(1);
    }
    wr_lod = sv;
}
static void mall_dyn(void)
{
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(8)); glBindTexture(0, 0);
    BEGIN(GL_QUADS); C(50, 54, 68);
    for (int e = 0; e < nXW; e++) if (XW[e].esc) {
        const XWedge *w = &XW[e];
        for (int k = 0; k < 9; k++) {
            float u = fmodf(k / 9.0f + frame * 0.006f, 1.0f), z0 = w->esc < 0 ? w->zb - (w->zb - w->za) * u : w->za + (w->zb - w->za) * u, z1 = z0 + 0.16f;
            if (z0 < w->za) z0 = w->za; if (z1 > w->zb) z1 = w->zb; if (z1 <= z0) continue;
            float y0 = xw_h(w, w->xa, z0, 0) + 0.02f, y1 = xw_h(w, w->xa, z1, 0) + 0.02f;
            V(w->xa + 0.12f, y0, z0); V(w->xb - 0.12f, y0, z0); V(w->xb - 0.12f, y1, z1); V(w->xa + 0.12f, y1, z1);
        }
    }
    END();
    for (int k = 0; k < 8; k++) {
        float p = fmodf(frame * 0.02f + k * 0.125f, 1.0f), an = k * 0.785f, x = cosf(an) * p * 1.5f, z = -1.0f + sinf(an) * p * 1.5f, y = 2.0f + 1.0f * p - 2.6f * p * p;
        if (y < 0.5f) y = 0.5f;
        box(x - 0.05f, y, z - 0.05f, x + 0.05f, y + 0.12f, z + 0.05f, 190, 226, 255);
    }
    float jh = 0.5f + 0.25f * sinf(frame * 0.11f);
    box(-0.07f, 2.0f, -1.07f, 0.07f, 2.0f + jh, -0.93f, 214, 238, 255);
}
static void flat(float x0, float z0, float x1, float z1, float y, int r, int g, int b);
static void zq(float x0, float y0, float x1, float y1, float z, int r, int g, int b);
#ifdef SK_DBG
volatile float dbg_v[18];
#endif
/* ---- THPS-style live move callout on the top screen (2D overlay over the 3D view) ----
 * The reference prints the move name and points as soon as it is recognised, with the spin degrees in
 * front of the move (FS 360 KICKFLIP) and the combo tally under it. The top screen is 3D only, so the
 * small font is packed once into a 256x128 paletted texture (index 0 clear, index 1 white) and drawn
 * through the screen's own perspective camera at z -0.21, as one quad per glyph. WP-7.142. */
static int ov_font_tex;
static void ov_font_init(void)
{
    if (ov_font_tex) return;
    static u8 idx[256 * 128] ALIGN(4);
    static u16 pal[256] ALIGN(4);
    memset(idx, 0, sizeof idx);
    int H = font_ui_bin[0];
    const u16 *tab = (const u16 *)(font_ui_bin + 4);
    const u8 *pix = font_ui_bin + 4 + 95 * 4;
    for (int c = 0; c < 95; c++) {
        int w = tab[c * 2], off = tab[c * 2 + 1];
        int cx = (c % 16) * 16, cy = (c / 16) * 16;
        for (int y = 0; y < H && y < 16; y++) for (int x = 0; x < w && x < 16; x++)
            if (pix[off + y * w + x] >= 64) idx[(cy + y) * 256 + cx + x] = 1;
    }
    pal[0] = 0; for (int i = 1; i < 256; i++) pal[i] = 0x7FFF;
    glGenTextures(1, &ov_font_tex);
    glBindTexture(0, ov_font_tex);
    DC_FlushRange(idx, sizeof idx); DC_FlushRange(pal, sizeof pal);
    if (!glTexImage2D(0, 0, GL_RGB256, 256, 128, 0, TEXGEN_TEXCOORD | GL_TEXTURE_COLOR0_TRANSPARENT, idx)) { tex_fail++; ov_font_tex = -1; }
    else glColorTableEXT(0, 0, 256, 0, 0, pal);
}
/* The top screen keeps its 48 degree perspective camera (near plane 0.2), so the overlay is placed at 0.21
 * units: inside the frustum and in front of every visible scene polygon (a rail right beside the bail camera
 * at 0.5 drew over the callout before). 256x192 maps to the view rectangle; no matrix switch. */
#define OV_Z (-0.21f)
static inline v16 ovx(int px) { return floattov16(((px / 256.0f) * 2.0f - 1.0f) * 0.12466f); }
static inline v16 ovy(int py) { return floattov16((1.0f - (py / 192.0f) * 2.0f) * 0.09350f); }
/* One pixel black drop shadow under each letter keeps it readable over the 3D view; there is no backing panel. */
static void ov_text(const char *s, int x, int y, int sc, int r, int g, int b)
{
    int H = font_ui_bin[0];
    const u16 *tab = (const u16 *)(font_ui_bin + 4);
    for (int pass = 0; pass < 2; pass++) {
        int px = x + (pass ? 0 : 1), py = y + (pass ? 0 : 1);
        glColor3b(pass ? r : 0, pass ? g : 0, pass ? b : 0);
        glBegin(GL_QUADS);
        for (const char *p = s; *p; p++) {
            int c = (u8)*p; if (c < 32 || c > 126) c = '?';
            int i = c - 32, w = tab[i * 2];
            if (w > 0) {
                int cx = (i % 16) * 16, cy = (i / 16) * 16;
                glTexCoord2t16(inttot16(cx), inttot16(cy)); glVertex3v16(ovx(px), ovy(py), floattov16(OV_Z));
                glTexCoord2t16(inttot16(cx + w), inttot16(cy)); glVertex3v16(ovx(px + w * sc), ovy(py), floattov16(OV_Z));
                glTexCoord2t16(inttot16(cx + w), inttot16(cy + H)); glVertex3v16(ovx(px + w * sc), ovy(py + H * sc), floattov16(OV_Z));
                glTexCoord2t16(inttot16(cx), inttot16(cy + H)); glVertex3v16(ovx(px), ovy(py + H * sc), floattov16(OV_Z));
            }
            px += (w - 1) * sc;
        }
        glEnd();
    }
}
/* ---- WP-7.150 dynamic NPCs for the unlockable levels: cinema patrons, Leather and Lace leathermen, prison weight
 * lifters and the SUV with Chris in it on Mountain Trail. Looks are built once in set_sk_look() via make_lv_npcs(). ---- */
static Look pat_look[4], leather_look[5], lift_look[2], suv_look;
#define PATRON_N 4
typedef struct { float x0, z0, x1, z1, x, z, yaw, dir, speed, ph; } Patron;
static Patron PT[PATRON_N];
static void patrons_reset(void)
{
    static const float ax[PATRON_N] = { -6.4f, 6.4f, -22.0f, -22.0f };
    static const float az[PATRON_N] = { 12.0f, 24.0f, 1.5f, 6.5f };
    static const float bx[PATRON_N] = { -6.4f, 6.4f, 22.0f, 22.0f };
    static const float bz[PATRON_N] = { 24.0f, 12.0f, 1.5f, 6.5f };
    static const float sp[PATRON_N] = { 0.028f, 0.026f, 0.024f, 0.026f };
    for (int k = 0; k < PATRON_N; k++) {
        PT[k] = (Patron){ ax[k], az[k], bx[k], bz[k], ax[k], az[k], 0, 1, sp[k], k * 1.7f };
        PT[k].yaw = atan2f(bx[k] - ax[k], bz[k] - az[k]) * DEG;
    }
}
static void patrons_tick(void)
{
    for (int k = 0; k < PATRON_N; k++) {
        Patron *s = &PT[k];
        float tx = s->dir > 0 ? s->x1 : s->x0, tz = s->dir > 0 ? s->z1 : s->z0;
        float dx = tx - s->x, dz = tz - s->z, dl = sqrtf(dx * dx + dz * dz);
        if (dl < 0.08f) { s->dir = -s->dir; tx = s->dir > 0 ? s->x1 : s->x0; tz = s->dir > 0 ? s->z1 : s->z0; dx = tx - s->x; dz = tz - s->z; dl = sqrtf(dx * dx + dz * dz); }
        if (dl > 0.001f) { float st = s->speed < dl ? s->speed : dl; s->x += dx / dl * st; s->z += dz / dl * st; s->yaw = atan2f(dx, dz) * DEG; }
        s->ph += 0.10f + s->speed * 2.2f;
        float px = s->x - sx, pz = s->z - sz;
        if (!bail_t && px * px + pz * pz < 0.6f && fabsf(sy - sbase(s->z)) < 1.6f) { bail(); say("WATCH THE MOVIE!"); }
    }
}
static void patrons_draw(void)
{
    int sv = wr_lod; wr_lod = 1;
    for (int k = 0; k < PATRON_N; k++) {
        const Patron *s = &PT[k]; Pose p; memset(&p, 0, sizeof p);
        if (!npc_vis(s->x, s->z, 30.0f)) continue;
        float h = pat_look[k].height, sw = sinf(s->ph);
        p.torso = 3; p.hipy = 9 * sw; p.twist = -7 * sw; p.sh[0] = 22 * sw; p.sh[1] = -22 * sw; p.roll[0] = p.roll[1] = 9; p.el[0] = p.el[1] = 16;
        solve_legs(&p, h, 0.985f * h, 22 * sw, -22 * sw, 5, 0); p.py += 0.02f * fabsf(sinf(s->ph));
        glPushMatrix(); glTranslatef(s->x * SC, 0, s->z * SC);
        draw_wrestler(&pat_look[k], 0, 0, s->yaw, &p, 44 + k);
        glPopMatrix(1);
    }
    wr_lod = sv;
}
static void leather_dyn(void)
{
    static const float lx[5] = { 3.0f, -3.5f, 19.0f, 24.0f, -21.0f }, lz[5] = { 3.0f, -1.5f, 4.0f, 8.0f, 4.0f };
    static const float ly[5] = { 0.0f, 0.0f, 0.6f, 0.6f, 0.0f }, lyaw[5] = { 20.0f, -160.0f, 180.0f, 180.0f, -90.0f };
    int sv = wr_lod; wr_lod = 1;
    for (int k = 0; k < 5; k++) {
        Pose p; float h = leather_look[k].height;
        if (k < 4) { float kk; int m = dancer_move(k + 1, &kk); dancer_move_pose(m, kk, h, &p); }
        else {   /* at the bar: leaning on the counter with a drink */
            float t = (float)frame * 0.05f, sw = sinf(t);
            memset(&p, 0, sizeof p); p.torso = 8 + 2 * sw; p.head = -4 + 3 * sinf(t * 0.7f); p.bank = 2 * sw;
            p.sh[0] = 55 + 6 * sw; p.roll[0] = 20; p.el[0] = 95; p.sh[1] = 20; p.roll[1] = 14; p.el[1] = 60;
            solve_legs(&p, h, 0.985f * h, 6 + 3 * sw, 10 - 3 * sw, 10, 0);
        }
        if (!npc_vis(lx[k], lz[k], 32.0f)) continue;
        glPushMatrix(); glTranslatef(lx[k] * SC, ly[k] * SC, lz[k] * SC);
        draw_wrestler(&leather_look[k], 0, 0, lyaw[k], &p, 50 + k);
        glPopMatrix(1);
    }
    wr_lod = sv;
}
static void prison_dyn(void)
{
    int sv = wr_lod; wr_lod = 1;
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(8)); glBindTexture(0, 0);
    for (int k = 0; k < 2; k++) {
        float cx = 11.6f + k * 2.2f, cz = k ? 0.85f : -0.85f, t = frame * 0.085f + k * 2.1f, up = 0.5f + 0.5f * sinf(t);
        Pose p; memset(&p, 0, sizeof p);
        p.body = -90; p.head = 10; p.hip[0] = p.hip[1] = 16; p.kn[0] = p.kn[1] = 62;
        p.sh[0] = 82 + 42 * up; p.sh[1] = 82 + 42 * up; p.el[0] = p.el[1] = 28; p.roll[0] = p.roll[1] = 8;
        p.py = pose_ground(&lift_look[k], &p, 0.54f);
        if (npc_vis(cx, cz, 32.0f)) {
            glPushMatrix(); glTranslatef(cx * SC, 0, cz * SC);
            draw_wrestler(&lift_look[k], 0, 0, 90, &p, 60 + k);
            glPopMatrix(1);
        }
        /* the barbell in his hands, rising and falling with the press */
        float by = 0.60f + 0.42f * up;
        if (npc_vis(cx + 0.35f, cz, 32.0f)) {
            glPushMatrix(); glTranslatef((cx + 0.35f) * SC, 0, cz * SC);
            box(-0.03f, by, -0.62f, 0.03f, by + 0.06f, 0.62f, 160, 164, 176);
            box(-0.09f, by - 0.16f, -0.62f, 0.09f, by + 0.22f, -0.48f, 30, 30, 36); box(-0.09f, by - 0.16f, 0.48f, 0.09f, by + 0.22f, 0.62f, 30, 30, 36);
            box(-0.07f, by - 0.11f, -0.47f, 0.07f, by + 0.17f, -0.43f, 200, 60, 50); box(-0.07f, by - 0.11f, 0.43f, 0.07f, by + 0.17f, 0.47f, 200, 60, 50);
            glPopMatrix(1);
        }
    }
    wr_lod = sv;
}
static void mountain_dyn(void)
{
    float b = sbase(28.0f);   /* the SUV sits at z 25.5..30.2 on the slope, facing the bottom (+z) */
    if (!npc_vis(0.0f, 28.0f, 40.0f)) return;
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(8)); glBindTexture(0, 0);
    /* dark green SUV: lower body, bonnet, roof, four pillars, bumpers, wheels and headlights; the sides are open so Chris shows */
    box(-2.2f, b + 0.35f, 25.5f, 2.2f, b + 1.05f, 30.2f, 28, 76, 48);
    box(-2.1f, b + 1.0f, 28.6f, 2.1f, b + 1.16f, 30.18f, 28, 76, 48);
    box(-1.95f, b + 1.55f, 26.0f, 1.95f, b + 1.78f, 29.0f, 24, 66, 42);
    box(-1.9f, b + 1.05f, 28.9f, -1.74f, b + 1.55f, 29.05f, 24, 66, 42); box(1.74f, b + 1.05f, 28.9f, 1.9f, b + 1.55f, 29.05f, 24, 66, 42);
    box(-1.9f, b + 1.05f, 26.05f, -1.74f, b + 1.55f, 26.2f, 24, 66, 42); box(1.74f, b + 1.05f, 26.05f, 1.9f, b + 1.55f, 26.2f, 24, 66, 42);
    box(-1.8f, b + 1.05f, 27.9f, -1.76f, b + 1.55f, 27.95f, 120, 170, 200); box(1.76f, b + 1.05f, 27.9f, 1.8f, b + 1.55f, 27.95f, 120, 170, 200);
    box(-1.8f, b + 1.16f, 29.0f, 1.8f, b + 1.55f, 29.04f, 100, 150, 180);
    box(-2.05f, b + 0.5f, 30.2f, -1.35f, b + 0.72f, 30.28f, 250, 240, 180); box(1.35f, b + 0.5f, 30.2f, 2.05f, b + 0.72f, 30.28f, 250, 240, 180);
    box(-2.24f, b + 0.36f, 25.46f, 2.24f, b + 0.56f, 25.52f, 40, 40, 46); box(-2.24f, b + 0.36f, 30.2f, 2.24f, b + 0.56f, 30.26f, 40, 40, 46);
    for (int i = 0; i < 4; i++) { float wx = (i & 1) ? 1.85f : -1.85f, wz = (i & 2) ? 29.3f : 26.4f; box(wx - 0.2f, b, wz - 0.52f, wx + 0.2f, b + 0.72f, wz + 0.52f, 14, 14, 16); }
    /* Chris in the passenger seat, looking at the gap */
    { Pose p; memset(&p, 0, sizeof p); float t = (float)frame * 0.06f;
      p.hip[0] = p.hip[1] = 78; p.kn[0] = p.kn[1] = 84; p.torso = 6 + 2 * sinf(t); p.head = 4 + 6 * sinf(t * 1.3f);
      p.sh[0] = 60; p.sh[1] = 60; p.el[0] = p.el[1] = 60; p.roll[0] = p.roll[1] = 8;
      p.py = pose_ground(&suv_look, &p, b + 0.58f);
      glPushMatrix(); glTranslatef(0.95f * SC, 0, 28.1f * SC);
      draw_wrestler(&suv_look, 0, 0, 0, &p, 21);
      glPopMatrix(1);
    }
}
static void make_lv_npcs(void)
{
    static const u16 pt_top[4] = { RGB15(18, 10, 8), RGB15(6, 12, 20), RGB15(20, 18, 10), RGB15(26, 8, 20) };
    static const u16 pt_pants[4] = { RGB15(6, 8, 14), RGB15(10, 8, 6), RGB15(5, 6, 10), RGB15(5, 6, 8) };
    for (int i = 0; i < 4; i++) {
        Look *d = &pat_look[i]; npc_look(d, 0, i % 4 + 1, 2, i % 4, 1, i == 2, 0, 0, 0, 0.97f + i * 0.015f, 1.0f + (i & 1) * 0.1f);
        d->top = pt_top[i]; d->pants = pt_pants[i]; d->boots = RGB15(4, 4, 5); d->accent = RGB15(12, 10, 8);
        d->hair = d->hair2 = RGB15(8, 5, 3); d->hairstyle = HAIR_SHORT; d->goatee = 0; d->fem = 0; d->bikini = 0; build_look_npc(d);
    }
    /* Leather and Lace: five big hairy leathermen. flags: 0 cap, 1 chaps, 2 short shorts, 3 chest hair; 0-2 bare chest, 3-4 dark vests */
    static const float lb_bld[5] = { 1.38f, 1.25f, 1.46f, 1.32f, 1.40f }, lb_hgt[5] = { 1.00f, 0.97f, 1.03f, 0.99f, 1.01f };
    static const u16 lb_pants[5] = { RGB15(6, 6, 8), RGB15(4, 4, 6), RGB15(9, 9, 12), RGB15(8, 6, 4), RGB15(5, 5, 6) };
    static const u16 lb_hair[5] = { RGB15(10, 7, 4), RGB15(18, 13, 8), RGB15(6, 4, 3), RGB15(24, 18, 10), RGB15(4, 3, 3) };
    static const u8 lb_hs[5] = { HAIR_SHORT, HAIR_CURLY, HAIR_SHORT, HAIR_MULLET, HAIR_SHORT };
    for (int i = 0; i < 5; i++) {
        Look *d = &leather_look[i]; npc_look(d, 0, 1 + (i & 3), 0, 0, 1, i == 2 ? 2 : (i & 1), 0, 0, 0, lb_hgt[i], lb_bld[i]);
        d->skin = i & 1 ? RGB15(28, 21, 16) : RGB15(30, 23, 17);
        d->pants = lb_pants[i]; d->top = i < 3 ? d->skin : RGB15(5, 5, 7); d->boots = RGB15(4, 4, 5); d->accent = RGB15(8, 8, 10);
        d->hair = lb_hair[i]; d->hair2 = lb_hair[i]; d->hairstyle = lb_hs[i]; d->fem = 0; d->bikini = 0;
        d->chest_hair = i < 3 ? 1 : 0; d->hat = (i == 1 || i == 4); d->chaps = i == 0; d->shorts = i == 2; d->sleeveless = 1;
        d->vest = i >= 3 ? 1 : 0;
        build_look_npc(d);
    }
    /* prison weight lifters: two inmates in grey-blue uniforms */
    for (int i = 0; i < 2; i++) {
        Look *d = &lift_look[i]; npc_look(d, 0, 2 + i, 0, 1, 1, 0, 0, 0, 0, 1.0f + i * 0.02f, 1.18f);
        d->top = RGB15(10, 14, 20); d->pants = RGB15(10, 14, 20); d->boots = RGB15(5, 5, 6); d->accent = RGB15(6, 9, 13);
        d->hair = d->hair2 = RGB15(8, 6, 4); d->hairstyle = HAIR_SHORT; d->fem = 0; d->bikini = 0; d->goatee = 0; build_look_npc(d);
    }
    /* Chris in the SUV passenger seat (Mountain Trail) */
    { Look *d = &suv_look; npc_look(d, 0, 2, 1, 1, 1, 1, 3, 2, 4, 1.0f, 1.10f);
      d->top = RGB15(3, 3, 4); d->pants = RGB15(5, 8, 15); d->boots = RGB15(4, 4, 5); d->accent = RGB15(20, 20, 22);
      d->hair = d->hair2 = RGB15(12, 8, 5); d->hairstyle = HAIR_SHORT; d->goatee = 1; d->fem = 0; d->bikini = 0; build_look_npc(d); }
}
static void trick_overlay(void)
{
    if (ivy_t > 0) {                             /* poison ivy: the controls itch for half a second */
        ov_font_init(); if (ov_font_tex <= 0) return;
        glMatrixMode(GL_MODELVIEW); glLoadIdentity(); glBindTexture(0, ov_font_tex); glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(7));
        int w = text_width(font_ui_bin, "POISON IVY IS ITCHY"); int sc = w * 2 <= 240 ? 2 : 1;
        ov_text("POISON IVY IS ITCHY", (256 - w * sc) / 2 < 4 ? 4 : (256 - w * sc) / 2, sc == 2 ? 146 : 156, sc, 255, 70, 60);
        glBindTexture(0, 0); glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        return;
    }
    int half = (air && !bail_t && grind < 0) ? (int)(fabsf(spin) + 132.0f) / 180 : 0;
    if (!call_t && !combo_n && !half) return;
    char l1[64] = "", l2[64] = "";
    int pts = 0, is_bail = 0;
    if (call_t > 0 && call_bank == 2) { strcpy(l1, "BAIL!"); strcpy(l2, "COMBO LOST"); is_bail = 1; }
    else {
        if (half > 0) spin_name(l1, sizeof l1, half, air_last, spin);
        else if (call_t > 0 && call_name[0]) snprintf(l1, sizeof l1, "%s", call_name);
        else if (combo_n && call_name[0]) snprintf(l1, sizeof l1, "%s", call_name);
        if (call_t > 0) pts = (half > 0 && !air_last[0]) ? 0 : call_pts;
        if (combo_n) snprintf(l2, sizeof l2, "COMBO %d x %d = %d", combo_pts, combo_n, combo_pts * combo_n);
        if (!l1[0]) { if (combo_n) strcpy(l1, "COMBO"); else return; }
    }
    ov_font_init();
    if (ov_font_tex <= 0) return;
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glBindTexture(0, ov_font_tex);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(7));
    int w = text_width(font_ui_bin, l1);
    int sc = (pts > 0) ? (w * 2 <= 188 ? 2 : 1) : (w * 2 <= 244 ? 2 : 1);
    int ty = sc == 2 ? 140 : 149;
    if (is_bail) ov_text(l1, 8, ty, sc, 255, 90, 80);
    else ov_text(l1, 8, ty, sc, 255, 255, 235);
    if (pts > 0) { char pb[16]; snprintf(pb, sizeof pb, "+%d", pts); int pw = text_width(font_ui_bin, pb); ov_text(pb, 248 - pw, 151, 1, 170, 255, 170); }
    if (l2[0]) ov_text(l2, 8, 173, 1, is_bail ? 255 : 180, is_bail ? 120 : 220, is_bail ? 110 : 255);
    glBindTexture(0, 0);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
}
static void skate_draw(void)
{
#ifdef SK_DBG
    dbg_v[0] = sx; dbg_v[1] = sz; dbg_v[2] = sy; dbg_v[3] = spd; dbg_v[4] = (float)air; dbg_v[5] = (float)vert; dbg_v[6] = vy; dbg_v[7] = (float)bail_t; dbg_v[8] = yaw; dbg_v[9] = spin; dbg_v[10] = (float)combo_pts; dbg_v[11] = (float)combo_n; dbg_v[12] = (float)grind; dbg_v[13] = (float)grab; dbg_v[14] = (float)cb_count; dbg_v[15] = (float)special; dbg_v[16] = (float)best_combo; dbg_v[17] = (float)best_spin;
#endif
    mus_tick(); sfx_svc();
    glClearColor(12, 18, 30, 31);
    if (scene == 2) glClearColor(3, 2, 4, 31); else if (scene) glClearColor(14, 20, 31, 31);
    if (g_bw && scene) glClearColor(g_bw == 2 ? 0 : 19, g_bw == 2 ? 0 : 19, g_bw == 2 ? 0 : 19, 31);
    /* The camera has one set of numbers per skater state, the way American Sk8land's camera does: its ov11
     * overlay carries Pos X/Y/Z, Look X/Y/Z, Pos Accel, Look Accel and Vert delay for the Vert, Ground, Grind,
     * Bail and Wallplant states (docs/research/sk8land). States here: 0 ground, 1 vert air, 2 grind, 3 bail,
     * 4 a small air. The distance, height, lag and aim values are our own, set from docs/THPS_REFERENCE.md. */
    int cst = bail_t ? 3 : grind >= 0 ? 2 : (air && vert) ? 1 : air ? 4 : 0;
    static const float CAM_DIST[5] = { 5.5f, 6.4f, 4.6f, 6.4f, 5.6f };
    static const float CAM_HGT[5]  = { 3.2f, 3.6f, 2.7f, 3.6f, 3.3f };
    static const float CAM_LAG[5]  = { 0.060f, 0.020f, 0.100f, 0.030f, 0.045f };   /* share of the turn taken a frame */
    static const float CAM_AIM[5]  = { 1.00f, 1.30f, 0.85f, 1.00f, 1.10f };       /* look-at height above the skater */
    float d = yaw - camyaw; while (d > 180) d -= 360; while (d < -180) d += 360;
    if (air || grind >= 0 || spd >= 0.02f) camyaw += d * CAM_LAG[cst];   /* slow air lag; the view does not swing while standing still */
    float fx = sinf(camyaw / DEG), fz = cosf(camyaw / DEG);
    /* The camera sat 5.5 m behind the skater with no bounds of its own, so riding the edge put it through the wall
     * and out over the open side of the park: the whole screen became sky. Keep it inside the walls and above the
     * tree canopies (3.5 m) instead. */
    float cdist = CAM_DIST[cst], chgt = CAM_HGT[cst];
    cam_spd += (spd - cam_spd) * 0.05f;
    cdist *= 1.0f + cam_spd * 1.2f;                                     /* distance grows a little with the smoothed speed */
    float sgx, sgz, cground = surf(sx, sz, &sgx, &sgz), cabove = air ? sy - cground : 0.0f; if (cabove < 0) cabove = 0;
    if (air && cabove > 0.6f) { float big = cabove - 0.6f; if (big > 2.0f) big = 2.0f; cdist += big * 0.4f; chgt += big * 0.35f; }   /* big air: pull back and lift */
    float aim = CAM_AIM[cst]; if (air) { float tilt = cabove * 0.12f; if (tilt > 0.6f) tilt = 0.6f; aim -= tilt; if (aim < 0.2f) aim = 0.2f; }   /* tilt the aim down with height */
    if (AX > 20) { cdist *= 0.88f; chgt *= 0.85f; }   /* big levels: ride closer and lower, so the skater fills the screen */
    float gbase = sbase(sz);                                             /* Mountain Trail: the ground tilts, so the camera rides above the slope under the skater */
    float ox = -fx * cdist, oz = -fz * cdist, cy = gbase + (sy - gbase) * 0.6f + chgt;   /* the old follow height, now bounded and occlusion-aware */
    if (cy < chgt) cy = chgt;
    float lim = 1.0f;                    /* pull the camera in along its own line of sight instead of sliding it sideways */
    if (ox < -1e-4f) { float t = (-(AX - 2.6f) - sx) / ox; if (t < lim) lim = t; }
    if (ox > 1e-4f) { float t = ((AX - 2.6f) - sx) / ox; if (t < lim) lim = t; }
    if (oz < -1e-4f) { float t = (-(AZ - 1.8f) - sz) / oz; if (t < lim) lim = t; }
    if (oz > 1e-4f) { float t = ((AZ - 1.8f) - sz) / oz; if (t < lim) lim = t; }
    for (int it = 0; it < 8; it++) {     /* and step in past the planters and hedges, which are not obstacles the skater hits */
        float cx0 = sx + ox * lim, cz0 = sz + oz * lim;
        if (!cam_hit(cx0, cy, cz0) || lim < 0.25f) break;
        lim *= 0.75f;
    }
    if (lim < 0.25f) lim = 0.25f; if (lim > 1.0f) lim = 1.0f;
    float cx = sx + ox * lim, cz = sz + oz * lim;
    if (cy < chgt) cy = chgt;
    if (is_mall && !cam_on && sy < 2.5f && (cx > 8.4f || cx < -8.4f)) cy = 2.2f;   /* on the ground floor under a balcony: stay beneath it or the deck hides the skater */
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    if (cam_on) { cam_x = cam_p[0]; cam_z = cam_p[2]; float dx = cam_t[0] - cam_p[0], dz = cam_t[2] - cam_p[2], l = sqrtf(dx * dx + dz * dz); cam_fx = l > 0.001f ? dx / l : 0; cam_fz = l > 0.001f ? dz / l : 1; }
    else { cam_x = cx; cam_z = cz; float dx = sx - cx, dz = sz - cz, l = sqrtf(dx * dx + dz * dz); cam_fx = l > 0.001f ? dx / l : 0; cam_fz = l > 0.001f ? dz / l : 1; }
    if (cam_on) gluLookAt(cam_p[0] * SC, cam_p[1] * SC, cam_p[2] * SC, cam_t[0] * SC, cam_t[1] * SC, cam_t[2] * SC, 0, 1, 0);
    else { float fox, foy; feel_shake_xy(&FEEL, &fox, &foy); feel_tick(&FEEL); gluLookAt((cx + fox) * SC, (cy + foy) * SC, cz * SC, sx * SC, (gbase + (sy - gbase) * 0.7f + aim) * SC, sz * SC, 0, 1, 0); }
    glCallList(scene ? dl_scene[scene] : dl_park);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(4)); glBindTexture(0, 0);
    for (int i = 0; i < 7; i++) if (!((letters >> i) & 1)) {
        float b = sinf(frame * 0.1f + i) * 0.15f;
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(4));
        float gxx, gzz, gy = surf(LET[i][0], LET[i][2], &gxx, &gzz); if (gy < 0) gy = 0;                                    /* shadow on the ground, shrinks as the letter rises */
        float sh = 0.30f - (LET[i][1] + b - gy) * 0.05f; if (sh < 0.12f) sh = 0.12f;
        glPolyFmt(POLY_ALPHA(14) | POLY_CULL_NONE | POLY_ID(5)); flat(LET[i][0] - sh, LET[i][2] - sh, LET[i][0] + sh, LET[i][2] + sh, gy + 0.02f, 0, 0, 0);
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(4));
        glPushMatrix(); glTranslatef(LET[i][0] * SC, (LET[i][1] + b) * SC, LET[i][2] * SC); glRotateY(frame * 4 + i * 50);
        letter3d(LWORD[i], 0.13f);
        glPopMatrix(1);
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(7));
        for (int k = 0; k < 2; k++) { float an = frame * 0.12f + i + k * 3.14f, sx2 = LET[i][0] + cosf(an) * 0.6f, sz2 = LET[i][2] + sinf(an) * 0.6f, sy2 = LET[i][1] + b + sinf(an * 2) * 0.3f;
            glPushMatrix(); glTranslatef(sx2 * SC, sy2 * SC, sz2 * SC); glRotateY(frame * 9); box(-0.05f, -0.05f, -0.01f, 0.05f, 0.05f, 0.01f, 255, 250, 200); glRotateZ(45); box(-0.05f, -0.05f, -0.01f, 0.05f, 0.05f, 0.01f, 255, 250, 200); glPopMatrix(1); }
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(4));
    }
    if (!scene) { gb_draw(); cb_draw(); }
    if (!scene && is_mall) { mall_dyn(); guards_draw(); shoppers_draw(); }
    if (!scene && is_cinema) patrons_draw();
    if (!scene && is_leather) leather_dyn();
    if (!scene && is_prison) prison_dyn();
    if (!scene && is_mountain) mountain_dyn();
    if (!scene && CAMP_N && CAMP_I == 2) walkers_draw();
    lights_on();
    float h = skater->height;
    // ---- what the body is doing -> target style
    float ph = 0.86f * h, hipB = 22, hipF = 32, spr = 9, torso = 12, head = -4, sh0 = 20, sh1 = 25, ro0 = 48, ro1 = 44, el0 = 20, el1 = 20, bank = 0, twist = 0;
    float lift = 0, bpitch = 0, byaw = 0, brollx = 0; int cls = MC_RUN;
    float carve = 0;
    if (!air && !bail_t && grind < 0 && !manual) {
        carve = ((keysHeld() & KEY_RIGHT) ? 1.0f : (keysHeld() & KEY_LEFT) ? -1.0f : 0) * (spd > 0.03f ? 1 : 0);
        bank = -carve * 7; twist = carve * 14; ro0 += carve * 8; ro1 -= carve * 8;
        /* One push stroke is about 1.6 a second at full speed, like the reference PUSH clip. The old line advanced
         * spd*0.9*6 radians a frame, about 7.7 strokes a second, which reads as a buzz and not as a push: the leg
         * moved 6 degrees at that rate. A stroke is now 18 degrees of hip, the front leg answers it, and the arms swing. */
        push_t += 0.167f * (0.3f + spd * 4.7f); float pp = sinf(push_t);
        hipB += 18 * pp; hipF -= 11 * pp; ph += pp * 0.030f * h; torso += pp * 4; ro0 += pp * 20; ro1 -= pp * 20;
    }
    if (crouch) { ph = 0.60f * h; hipB = 62; hipF = 70; spr = 12; torso = 34; head = -10; sh0 = -25; sh1 = 35; ro0 = 22; ro1 = 30; el0 = 30; el1 = 30; cls = MC_GRAPPLE; }
    if (air && !grab) {                                  // pop and tuck: arms up, legs gather under the board
        float k = air_t < 6 ? air_t / 6.0f : 1;
        bpitch += air_att * 12.0f; torso += air_att * 8.0f;   /* air attitude tilts the board and the shoulders */
        /* a real air silhouette: hips folded, torso over the knees, arms out for balance. It used to keep the standing
         * torso, which is why the skater looked like he was on the ground with a spinning board under him. */
        ph = (0.90f - 0.24f * k) * h; hipB = 30 + 50 * k; hipF = 40 + 50 * k; spr = 10; torso = 22 + 8 * k; head = -12; sh0 = 40 + 40 * k; sh1 = 50 + 30 * k; ro0 = 78; ro1 = 70; el0 = 24; el1 = 24; cls = MC_AERIAL;
        float fl = fabsf(bc[0] - bt[0]) + fabsf(bc[1] - bt[1]) + fabsf(bc[2] - bt[2]);
        if (fl > 6) { lift = -0.30f; ph = 0.80f * h; hipF = 78; hipB = 70; }   // board spins under the feet while the legs are pulled up
        /* The legs play the trick. A kickflip flicks the front foot out and gathers the back knee; a heelflip is the
         * mirror; a shove-it pulls both knees up and spreads them; an impossible throws both legs back; the varials
         * add a torso twist. The move is over 18 frames and eases in and out, so it reads as one motion, not a jump
         * from pose to pose. air_roll also leans the whole body with the flip (see skate_draw), so the skater no
         * longer hangs bolt upright over a spinning board. */
        if (flip_kind && air_t >= flip_t && air_t - flip_t < 18) {
            float f = (air_t - flip_t) / 18.0f, a = sinf(f * 3.14159f);
            if (flip_kind == 3 || flip_kind == 7) { hipF -= 62 * a; hipB += 44 * a; torso += 12 * a; ph -= 0.11f * h * a; }       // kickflip / varial kickflip: front foot flicks out
            else if (flip_kind == 4 || flip_kind == 6 || flip_kind == 8) { hipB -= 62 * a; hipF += 44 * a; torso -= 10 * a; ph -= 0.11f * h * a; }   // heelflip family: back foot flicks out
            else if (flip_kind == 2) { hipB += 58 * a; hipF += 58 * a; spr += 14 * a; ph -= 0.14f * h * a; }                     // pop shove-it: both knees up, feet apart
            else if (flip_kind == 1) { hipB -= 64 * a; hipF -= 64 * a; torso -= 18 * a; head += 8 * a; }                        // impossible: legs swing back, body leans out
            else { hipF += 40 * a; hipB -= 40 * a; twist += 16 * a; }                                                           // hardflip and the rest: back foot out, torso turns
        }
        brollx = 0;
    }
    if (grab > 0) {
        const Grab *g = &GRABS[grab - 1];
        /* METHOD (6) is a tweak, not a tuck: the pelvis stays high and the legs sweep back. The old shared 0.52
         * pelvis with 100 degree hips folded him into a squat, which the owner read as the skater sitting down. */
        ph = g->body * h; hipB = g->hipB; hipF = g->hipF; spr = 16; torso = g->torso; head = -14;
        sh0 = 30; sh1 = 30; ro0 = 40; ro1 = 40; el0 = 30; el1 = 30;
        if (g->hand) { sh1 = g->sh; ro1 = g->roll; el1 = 5; sh0 = 10; ro0 = 80; } else { sh0 = g->sh; ro0 = g->roll; el0 = 5; sh1 = 10; ro1 = 80; }
        lift = g->lift; bpitch = g->pitch; byaw = g->byaw; cls = MC_AERIAL; bpitch += air_att * 8.0f;
    }
    if (grind >= 0) {
        float gs = (grind >= 0 && IS_LIP(gtype)) ? lbal : gbal;
        ph = 0.66f * h; hipB = 34; hipF = 46; spr = 10; torso = 12 + gs * 5; sh0 = 12; sh1 = 22; ro0 = 62 + gs * 26; ro1 = 62 - gs * 26; el0 = 20; el1 = 20; bank = gs * 9; cls = MC_DODGE;
        if (gtype == 2) { bpitch = 20; hipB = 18; hipF = 55; ph = 0.68f * h; }           // nosegrind: tail up
        if (gtype == 1) { bpitch = -20; hipB = 55; hipF = 18; ph = 0.68f * h; }          // 5-0: nose up
        if (gtype == 3) { byaw = 90; ph = 0.62f * h; torso = 16; }                        // boardslide: board across the rail
        if (gtype == 4) { byaw = 90; bpitch = 22; ph = 0.64f * h; }                       // lipslide
        if (gtype == 5) { ph = 0.62f * h; hipB = 60; hipF = 50; bpitch = -12; sh0 = 40; sh1 = 40; }   // smith: back truck down, nose over
        if (gtype == 6) { ph = 0.64f * h; hipB = 50; hipF = 60; bpitch = 14; torso = 18; }          // feeble: back truck over, nose down
        if (gtype == 7) { byaw = 90; bpitch = -22; ph = 0.64f * h; }                      // tailslide
        if (gtype == 8) { byaw = 60; torso = 14; ph = 0.66f * h; }                        // crooked
        if (gtype == 9) { byaw = 90; torso = 24; ph = 0.62f * h; }                        // hurricane
        if (gtype == 10) { bpitch = 18; torso = 10; ph = 0.66f * h; }                     // salad
        if (gtype == 11) { byaw = 70; bpitch = 10; ph = 0.64f * h; }                      // suski
        if (gtype == 12) { bpitch = 30; hipB = 20; hipF = 60; ph = 0.64f * h; }           // noseblunt
        if (gtype == 13) { bpitch = -30; hipB = 60; hipF = 20; ph = 0.64f * h; }          // blunt
        if (gtype == 14) { byaw = 70; torso = 20; ph = 0.64f * h; }                       // overcrook
        if (IS_LIP(gtype)) {                                                             /* eight stalls; the balance meter is the mechanic */
            int li = gtype - LIP_SET;
            ph = 0.66f * h; hipB = 30 + li * 3; hipF = 44 - li * 2; torso = 12 + li * 2;
            sh0 = 70; sh1 = 30 + li * 8; ro0 = 20; ro1 = 70; bpitch = (li & 1) ? 16 : -16; byaw = (li == 3 || li == 7) ? 90 : 0;
            if (li == 5) { ph = 0.82f * h; sh0 = 120; sh1 = 20; bpitch = 40; }            /* handplant: hand down on the coping */
            if (li == 2) { hipB = 60; hipF = 60; bpitch = 20; }                           /* eggplant: crouched over the lip */
        }
        lift = 0.0f;
    }
    if (manual) {
        ph = 0.80f * h; torso = 10 - mbal * 6; sh0 = 25; sh1 = 25; ro0 = 60 + mbal * 20; ro1 = 60 - mbal * 20; bank = mbal * 6; cls = MC_DODGE;
        bpitch = manual > 0 ? -14.0f : 14.0f; hipB = manual > 0 ? 30 : 12; hipF = manual > 0 ? 12 : 30;
        if (mflat_t) {   /* a flatland trick holds its own pose for half a second */
            int fk = mflat_kind;
            if (fk == 1) { hipB += 30; hipF -= 20; ph += 0.04f * h; }         /* pogo: knees up */
            else if (fk == 2) { sh0 = 140; sh1 = 140; torso = -10; ro0 = ro1 = 10; }   /* handstand: arms up */
            else if (fk == 3) { byaw = 40; torso = 20; }                       /* casper: board turned */
            else if (fk == 4) { sh0 = 120; sh1 = 40; bpitch += 30; }           /* truck stand */
            else if (fk == 5) { sh0 = 130; sh1 = 60; hipB += 20; }             /* switch foot pogo */
            else if (fk == 6) { byaw = -40; torso = -18; }                     /* anticasper */
            else if (fk == 7) { byaw = 20; bpitch += 25; torso = 14; }         /* to rail */
            else if (fk == 8) { byaw = -20; bpitch -= 25; torso = -14; }       /* finger flip 180 */
            else if (fk == 9) { sh0 = 150; sh1 = 150; torso = -20; }           /* handflip */
            else { bpitch += 20; torso = 16; twist += 14; }                    /* half cab impossible */
        }
    }
    if (land_t > 0 && !air && grind < 0 && !manual && !bail_t) {   /* the four landing clips: the dip fades out over land_dur frames */
        float lt = land_t / (float)land_dur;                      /* 1 at touchdown, 0 when the landing is done */
        static const float LOW[4] = { 0.74f, 0.50f, 0.78f, 0.60f };   /* body height: LAND, HIGH, LANDMANUAL, CROUCHED */
        static const float ABS[4] = { 34.0f, 70.0f, 22.0f, 54.0f };   /* how deep the legs take the drop */
        ph = (0.86f - (0.86f - LOW[land_kind]) * lt) * h;
        hipB = 22 + ABS[land_kind] * lt; hipF = 32 + ABS[land_kind] * 0.9f * lt;
        torso = 12 + (land_kind == LAND_HIGH ? 32 : 20) * lt; head = -4 - 8 * lt;
        sh0 = 20 + 55 * lt; sh1 = 25 + 45 * lt; ro0 = 48 + 18 * lt; ro1 = 44 + 18 * lt; el0 = 20 + 12 * lt; el1 = 20 + 12 * lt;
        if (land_kind == LAND_MANUAL) { bpitch = -16.0f * lt; hipB = 10; hipF = 12 + 24 * lt; }   /* landed out of a manual: nose still up */
        cls = MC_GRAPPLE;
    }
    // smooth scalar style; tail/nose pitch lifts the board off the deck pivot so one truck stays on the surface
    float k = 0.32f; s_ph += (ph - s_ph) * k; s_hipB += (hipB - s_hipB) * k; s_hipF += (hipF - s_hipF) * k; s_spread += (spr - s_spread) * k;
    float tpiv = fabsf(sinf((bpitch + board_pitch_extra) / DEG)) * 0.26f;
    float base_board = 0.1f + tpiv + (grind >= 0 ? 0.04f : 0);
    float soleY = base_board + lift + 0.025f;
    Pose t; memset(&t, 0, sizeof t);
    t.torso = torso; t.head = head; t.sh[0] = sh0; t.sh[1] = sh1; t.roll[0] = ro0; t.roll[1] = ro1; t.el[0] = el0; t.el[1] = el1; t.bank = bank; t.twist = twist;
    t.px = 0;
    float bodyfall = 0;
    Pose p;
    if (bail_t) {                                       // bail chain: tumble, lie, get up (scaled by the fall)
        float bt_ = bail_tot - bail_t;
        if (bt_ < 22.0f) t.body = -90.0f * (bt_ / 22.0f);
        else if (bt_ < 42.0f) t.body = -90.0f;
        else { float u = (bt_ - 42.0f) / (float)(bail_getup > 0 ? bail_getup : 1); if (u > 1.0f) u = 1.0f; t.body = -90.0f * (1.0f - u); }
        t.sh[0] = t.sh[1] = 120; t.kn[0] = 30; t.kn[1] = 10; t.hip[0] = t.hip[1] = 10; t.torso = 0;
        static int lastbail;
        if (!lastbail) { motion_hit(&sk_m, 1.0f); motion_fall(&sk_m, 0.5f, 2.0f); }
        lastbail = bail_t == bail_tot ? 0 : 1; if (bail_t == 1) lastbail = 0;
        motion_step(&sk_m, &t, MC_FALL, &p);
        /* The fallen body is put on the surface under it, measured from the pose, instead of a fixed drop of 0.9: the
         * lowest part of the body touches the ground on every frame, on the flat and on a ramp alike. This is the rule
         * the reference uses (its height word reads exactly the surface before and after an ollie, never below it). */
        p.py = pose_ground(skater, &p, 0.0f);
    } else {
        motion_step(&sk_m, &t, cls, &p);
        solve_legs(&p, h, s_ph, s_hipB, s_hipF, s_spread, soleY);
        p.body = 0;
    }
    (void)bodyfall;
    // ---- draw: world transform -> board frame
    float gx, gz; surf(sx, sz, &gx, &gz);
    if (!air && grind < 0 && !bail_t) {                  // lean the board and rider onto the slope they are standing on
        float sf = gx * sinf(yaw / DEG) + gz * cosf(yaw / DEG), sl = gx * cosf(yaw / DEG) - gz * sinf(yaw / DEG);
        pitch_s += (atanf(sf) * DEG - pitch_s) * 0.3f; roll_s += (atanf(sl) * DEG - roll_s) * 0.3f;
    } else if (air) { float tp = vy * 220; if (tp > 40) tp = 40; if (tp < -40) tp = -40; if (vert) tp *= 0.8f; pitch_s += (tp - pitch_s) * 0.15f; if (pitch_s < 8.0f) pitch_s += (8.0f - pitch_s) * 0.25f; roll_s *= 0.9f;
        /* the body leans with the flip instead of staying plumb over the board */
        float want = 0;
        if (flip_kind && air_t >= flip_t && air_t - flip_t < 18) {
            float f = (air_t - flip_t) / 18.0f, a = sinf(f * 3.14159f);
            want = (flip_kind == 4 || flip_kind == 6 || flip_kind == 8) ? 34.0f * a : (flip_kind == 2 || flip_kind == 1) ? -12.0f * a : -34.0f * a;
        }
        air_roll += (want - air_roll) * 0.35f;
    }
    else { pitch_s *= 0.8f; roll_s *= 0.8f; air_roll *= 0.7f; }
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(5)); glBindTexture(0, 0);
    if (hide_rider) { }
    else if (!bail_t) {
        glPushMatrix();
        glTranslatef(sx * SC, sy * SC, sz * SC);
        glRotateY(yawvis);
        glRotateX(-pitch_s); glRotateZ(roll_s + air_roll);
        if (bflip_t) { float bf = (1.0f - bflip_t / 24.0f) * 360.0f * bflip_dir;
            glTranslatef(0, 0.8f * SC, 0); glRotateX(bf); glTranslatef(0, -0.8f * SC, 0); }   /* BACKFLIP / FRONT FLIP: the whole body turns */
        glPushMatrix(); glTranslatef(0, base_board * SC, 0);
        glRotateY(byaw);
        float savedp = board_pitch_extra; board_pitch_extra += bpitch;
        draw_board(lift);
        board_pitch_extra = savedp;
        glPopMatrix(1);
        wr_lod = scene ? 1 : 0; draw_wrestler(skater, 0, 0, 80 + byaw, &p, 2); wr_lod = 0;
        if (special >= 100) {                             /* full meter: gold gleam orbiting the skater */
            glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(7)); glBindTexture(0, 0);
            for (int i = 0; i < 4; i++) { float a = frame * 0.16f + i * 1.5708f, gx0 = cosf(a) * 0.34f, gz0 = sinf(a) * 0.34f, gy0 = 0.45f + sinf(frame * 0.22f + i * 1.7f) * 0.18f;
                box(gx0 - 0.025f, gy0, gz0 - 0.025f, gx0 + 0.025f, gy0 + 0.06f, gz0 + 0.025f, 255, 226 - (i & 1) * 30, 60 + (i & 1) * 40); }
        }
        if (grind >= 0 && (frame & 1)) {                  // sparks off the trucks
            glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(7)); glBindTexture(0, 0);
            for (int i = 0; i < 3; i++) { float rx = (rand() % 100 - 50) * 0.004f, rz = (rand() % 100 - 50) * 0.01f, ry = (rand() % 100) * 0.002f;
                box(rx, 0.0f + ry, rz, rx + 0.03f, 0.03f + ry, rz + 0.03f, 255, 210 - (rand() & 60), 60); }
        }
        glPopMatrix(1);
    } else {
        glPushMatrix();
        glTranslatef(sx * SC, sy * SC, sz * SC);
        glRotateY(yawvis);
        wr_lod = scene ? 1 : 0; draw_wrestler(skater, 0, 0, 80, &p, 2); wr_lod = 0;
        glPopMatrix(1);
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(5)); glBindTexture(0, 0);
        glPushMatrix();
        glTranslatef(bx_w * SC, by_w * SC, bz_w * SC); glRotateY(yawvis + bspin * (bail_tot - bail_t)); glRotateZ(bspin * 3 * (bail_t > 40 ? 1 : 0) * (bail_tot - bail_t) * 0.2f);
        draw_board(0);
        glPopMatrix(1);
    }
    if (!bail_t && !scene && fabsf(gz) < 0.4f && fabsf(gx) < 0.4f) {                       // blob shadow on the ground
        float gy = surf(sx, sz, &gx, &gz) + 0.012f, base = 0;
        glPolyFmt(POLY_ALPHA(12) | POLY_CULL_NONE | POLY_ID(6)); glBindTexture(0, 0);
        glBegin(GL_QUADS); glColor3b(0, 0, 0);
        float gh = surf(sx, sz, &gx, &gz); base = sy - gh;
        float r = 0.5f - base * 0.06f; if (r < 0.2f) r = 0.2f;
        for (int i = 0; i < 8; i += 2) {
            float a0 = i * 0.785f, a1 = (i + 1) * 0.785f, a2 = (i + 2) * 0.785f;
            V(sx, gy, sz); V(sx + cosf(a0) * r, gy, sz + sinf(a0) * r); V(sx + cosf(a1) * r, gy, sz + sinf(a1) * r); V(sx + cosf(a2) * r, gy, sz + sinf(a2) * r);
        }
        glEnd();
    }
    if (scene) scene_extras();
    trick_overlay();
    glFlush(0);
}

/* Rail grinds are table rows 0..14. The lip tricks are gtype LIP_SET + the table's lip row 0..7. */

/* ---- one move book: ds/shared/skate_tricks.h, generated from the kit's Sk.TRICKS (107 tricks, 8 types) ---- */
static int flip_code(int dirx, int diry, u32 kh)
{
    int c = 0;
    if (diry > 0) c = dirx < 0 ? 5 : dirx > 0 ? 6 : 1;
    else if (diry < 0) c = dirx < 0 ? 7 : dirx > 0 ? 8 : 2;
    else if (dirx < 0) c = 3; else if (dirx > 0) c = 4;
    if (kh & KEY_L) c = c == 1 ? 9 : c == 2 ? 10 : c == 3 ? 11 : c == 4 ? 12 : c;
    else if (kh & KEY_R) c = c == 1 ? 13 : c == 2 ? 14 : c == 3 ? 15 : c == 4 ? 16 : c;
    return c;
}
static const Trick *flip_trick(int dirx, int diry, u32 kh)
{
    int code = flip_code(dirx, diry, kh);
    const Trick *t = trick_by_input(TT_FLIP, code);
    return t ? t : trick_by_input(TT_FLIP, 0);
}
/* The move book has explicit DOUBLE KICKFLIP (input 17) and DOUBLE HEELFLIP (input 18) rows. Any other
 * flip repeated in the same air is named DOUBLE/TRIPLE with the base move, so a second Y on RIGHT+Y is
 * DOUBLE HEELFLIP (it used to be DOUBLE DOUBLE KICKFLIP because the double row was picked and then prefixed). */
static const Trick *double_flip(const Trick *base)
{
    if (!base || base->type != TT_FLIP) return 0;
    if (base->input == 0) return trick_by_input(TT_FLIP, 17);
    if (base->input == 2) return trick_by_input(TT_FLIP, 18);
    return 0;
}
static const Trick *gtrick(int g) { return IS_LIP(g) ? trick_nth(TT_LIP, g - LIP_SET) : trick_nth(TT_GRIND, g); }
static const char *gname(int g) { const Trick *t = gtrick(g); return t ? t->name : "GRIND"; }
static int gpts(int g) { const Trick *t = gtrick(g); return t ? t->pts : 100; }
/* the pad direction picks the row, as the move book prints it: X alone, X + one pad, X twice for the rest */
static int rail_gt(int dn)
{
    switch (dn) {
    case 1: return 2;    /* UP: nosegrind */
    case 2: return 1;    /* DOWN: 5-0 */
    case 5: return 8;    /* UP+LEFT: crooked */
    case 6: return 14;   /* UP+RIGHT: overcrook */
    case 7: return 6;    /* DOWN+LEFT: feeble */
    case 8: return 5;    /* DOWN+RIGHT: smith */
    case 4: return 7;    /* RIGHT: tailslide */
    default: return -1;  /* X alone: 50-50 or boardslide, by the angle */
    }
}
static int lip_gt(int dn)
{
    switch (dn) { case 1: return LIP_SET + 1; case 2: return LIP_SET + 2; case 3: return LIP_SET + 3;
                  case 4: return LIP_SET + 4; case 5: return LIP_SET + 5; case 6: return LIP_SET + 6; default: return -1; }
}

/* held = 1 means X is held, not pressed this frame. A held X is how a THPS player takes a ledge on the way
 * down out of an air, so it reaches a little further and it only works while the board is coming down: a held
 * X used to take the coping the moment the air started, which turned every vert air into a grind. */
static int try_grind(u32 kh, int dirx, int held)          // snap to the nearest rail / ledge / coping line
{
    if (held && air && vy > -0.02f) return 0;             /* held X: on the way down, not at the top of the air */
    for (int i = 0; i < NRAIL; i++) {
        const Rail *r = &RAILS[i];
        float rx = r->x1 - r->x0, rz = r->z1 - r->z0, len = sqrtf(rx * rx + rz * rz);
        float t = ((sx - r->x0) * rx + (sz - r->z0) * rz) / (len * len);
        if (t < 0 || t > 1) continue;
        if (i == g_last && g_left) continue;          /* the rail just left: ride away from it before it can catch again */
        if (still_t && r->kind == 2) continue;        /* just dropped in: do not grab the same coping again */
        float px = r->x0 + rx * t - sx, pz = r->z0 + rz * t - sz;
        float rsb = sbase(sz);
        if (px * px + pz * pz < (held ? 3.4f : 0.9f) && sy - rsb > r->h - 1.2f && sy - rsb < r->h + 1.9f) {   /* tight on a fresh press, wide only for held X */
            grind = i; gpos = t * len; gbal = 0; gvel = 0; lbal = 0; lvel = 0; grab = 0; air = 0; vert = 0; manual = 0;
            if (spd < 0.12f) spd = 0.12f;                       /* on a rail he always travels: never stuck on the spot */
            gdir = (sinf(yaw / DEG) * rx + cosf(yaw / DEG) * rz) >= 0 ? 1 : -1;
            yaw = atan2f(rx * gdir, rz * gdir) * DEG; yawvis = yaw;
            { int dn = dirn(dirx, (kh & KEY_UP) ? 1 : (kh & KEY_DOWN) ? -1 : 0);   /* the pad picks the trick; the list is the owner's */
              if (r->kind == 2) {
                  int lg = lip_gt(dn);
                  if (lg >= 0) { gtype = lg; stall_t = 0; hp_done = 0; }   /* direction on the coping: the lip rows */
                  else {                                            /* X alone: a grind that travels along the coping */
                      float along = fabsf(sinf(yaw / DEG) * rx + cosf(yaw / DEG) * rz) / (len > 0.01f ? len : 1.0f);
                      gtype = along > 0.55f ? 0 : 3; stall_t = 0; hp_done = 0;
                  }
              }
              else {
                  int gg = rail_gt(dn);
                  if (gg >= 0) gtype = gg;
                  else {                                            /* X alone: parallel is a 50-50, across is a boardslide */
                      float along = fabsf(sinf(yaw / DEG) * rx + cosf(yaw / DEG) * rz) / (len > 0.01f ? len : 1.0f);
                      gtype = along > 0.55f ? 0 : 3;
                  }
              }
              add_trick(gname(gtype), gpts(gtype));
            }
            gtap_t = 0;
            bank_t = 0; land_win = 0;
            board_reset(); special_on = 0;
            return 1;
        }
    }
    return 0;
}

/* Ollie onto the coping and grind it. X catches the pipe from a little way off; with no X only the board touching
 * it, coming down, locks on. A vert air is left alone, so the ramp still throws you out and back. */
static int cope_catch(u32 kh)
{
    int wantx = (kh & KEY_X) != 0;
    for (int i = 0; i < NRAIL; i++) {
        const Rail *r = &RAILS[i];
        if (r->kind != 2) continue;
        float rx = r->x1 - r->x0, rz = r->z1 - r->z0, len = sqrtf(rx * rx + rz * rz);
        float t = ((sx - r->x0) * rx + (sz - r->z0) * rz) / (len * len);
        if (t < 0 || t > 1) continue;
        if (i == g_last && g_left) continue;          /* the coping just left: ride away before it can catch again */
        if (still_t) continue;                         /* just dropped in: do not stick to the coping again */
        float px = r->x0 + rx * t - sx, pz = r->z0 + rz * t - sz, d2 = px * px + pz * pz;
        if (wantx) { if (vy > -0.02f || d2 > 1.0f) continue; }   /* held X: the coping on the way down, and only near it */
        else if (!(vy <= 0.01f && d2 < 0.05f && !vert)) continue;   /* board on the pipe and coming down */
        float rsb = sbase(sz);
        if (sy - rsb < r->h - (wantx ? 1.0f : 0.35f) || sy - rsb > r->h + (wantx ? 0.75f : 0.9f)) continue;
        grind = i; gpos = t * len; gbal = 0; gvel = 0; lbal = 0; lvel = 0; grab = 0; air = 0; vert = 0; manual = 0; vy = 0;
        if (spd < 0.12f) spd = 0.12f;                         /* on the coping he always travels: never stuck on the spot */
        gdir = (sinf(yaw / DEG) * rx + cosf(yaw / DEG) * rz) >= 0 ? 1 : -1;
        yaw = atan2f(rx * gdir, rz * gdir) * DEG; yawvis = yaw;
        { int dx = (kh & KEY_RIGHT) ? 1 : (kh & KEY_LEFT) ? -1 : 0;
          int dn = dirn(dx, (kh & KEY_UP) ? 1 : (kh & KEY_DOWN) ? -1 : 0);
          int lg = lip_gt(dn);
          if (lg >= 0) gtype = lg;   /* direction on the coping: the lip trick */
          else {   /* X alone on the coping: a grind that travels along the lip, not a stall in one spot */
              float along = fabsf(sinf(yaw / DEG) * rx + cosf(yaw / DEG) * rz) / (len > 0.01f ? len : 1.0f);
              gtype = along > 0.55f ? 0 : 3;
          }
          stall_t = 0; hp_done = 0;
          add_trick(gname(gtype), gpts(gtype)); }
        gtap_t = 0;
        bank_t = 0; land_win = 0; board_reset(); special_on = 0;
        return 1;
    }
    return 0;
}

static void land(void)
{
    wr_t = 0;
    int fromvert = vert, ah = air_t;
    sfx_noise(900, 90); air = 0; vert = 0; vy = 0; grab = 0; vturn_done = 0; flip_kind = 0;
    float err = fabsf(bc[0] - bt[0]) + fabsf(bc[1] - bt[1]) + fabsf(bc[2] - bt[2]);
    float sp = fmodf(fabsf(spin), 180.0f); if (sp > 90) sp = 180 - sp;
    /* Tony Hawk's landing rule: a spin never bails. Only a flip that is nowhere near round puts you down; a spin
     * that comes up short just scores fewer half turns. Landing switch is a little tighter; SWITCH softens it. */
    float tol = (CF.land_base + SVST[2] * CF.land_air) * CF.land_win;
    if (sw) { tol -= 10.0f - 2.0f * SVST[8]; if (tol < 20.0f) tol = 20.0f; }
    if (err > tol) { bail(); air_t = 0; return; }
    air_t = 0;
    if (xfer_spine && xfer_done) add_misc(3);   /* SPINE TRANSFER paid when the board lands on the far transition */
    else if (xfer_hip && xfer_done) add_trick("HIP TRANSFER", 350);
    xfer_spine = xfer_hip = xfer_done = 0;
    /* Four landing clips, as Proving Ground has them (LAND, HIGH_LANDING, LANDMANUAL, CROUCHEDLAND). The clip comes
     * from what happened, not from one pose for every landing: a big drop absorbs deeper and stays down longer, a
     * landing out of a manual keeps the nose up, a landing with B held stays crouched. 40 air frames is about the
     * height where the reference switches to its high landing. */
    land_kind = ah > 40 ? LAND_HIGH : was_manual ? LAND_MANUAL : (keys_held() & K_OLLIE) ? LAND_CROUCH : LAND_PLAIN;
    land_dur = land_kind == LAND_HIGH ? 22 : land_kind == LAND_CROUCH ? 18 : land_kind == LAND_MANUAL ? 12 : 10;
    land_t = land_dur; was_manual = 0;
    /* landing grade (THPS): a board that comes round square and a straight landing earn the bonus. The grade is the
     * flip error, as the reference has it: a spin never bails and never makes a landing sloppy, so the spin only
     * nudges the grade by a fifth of a step instead of a step of its own. */
    if (ah > 12 && combo_n) { float q = err / tol + sp / 400.0f;
        if (q < 0.35f) add_trick("PERFECT LANDING", 120); else if (q > 0.8f) add_trick("SLOPPY LANDING", 15); }
    if (gap_in >= 0) { if (!in_gap(sx, sz)) add_trick(XG[gap_in].name, XG[gap_in].pts); gap_in = -1; }
    /* The mall balcony drop: off the upper deck and down onto the concourse or food court is its own gap trick. */
    if (is_mall && mall_drop) { if (sy < 2.0f) add_trick("BALCONY GAP", 1500); mall_drop = 0; }
    /* Leather and Lace: land a real air on the lit dance floor in the middle of the club (WP-7.150) */
    if (is_leather && ah > 6 && fabsf(sx) < 8.0f && fabsf(sz) < 8.0f) add_trick("DANCE FLOOR", 300);
    /* The spin is named with the trick it was made with, as the reference scoreboard does: 540 KICKFLIP, 360
     * HEELFLIP, 720 INDY. With no trick it is a plain 540 SPIN. It also pays the reference's spin multiplier:
     * 180 1.5x, 360 2x, 540 3x, 720 5x, 900 9x, and two more for every half turn past that. */
    int half = (int)(fabsf(spin) + 132) / 180;   /* the reference banks a half turn up to 132 degrees past it */
    if (half > best_spin) best_spin = half;
    if (half) {
        char b[80]; spin_name(b, sizeof b, half, air_last, spin);
        static const int SPIN_MULT[6] = { 0, 15, 20, 30, 50, 90 };
        int m = half < 6 ? SPIN_MULT[half] : 90 + (half - 5) * 20;
        add_trick(b, 100 * m / 10); if (fromvert) combo_pts += half * 100;
    }
    if (half & 1) sw = !sw;   /* an odd number of half turns lands in switch stance */
    spin_acc = 0; air_last[0] = 0; air_att = 0; air_lv = lv_t = q180_t = qtap_dir = qtap_t = 0;
    if (fromvert && ah > 22) add_trick(ah > 44 ? "BIG AIR" : "VERT AIR", ah * 4);
    if (fromvert) { spd += ah * 0.0014f; if (spd > 0.44f) spd = 0.44f; }   /* a big air comes back down with the speed it earned: momentum builds from ramp to ramp */
    /* the spin never changed where the skater was travelling: the travel heading is yaw + spin, so landing fakie (a half turn) keeps going the same way */
    yaw += spin; spin = 0;
    /* A vert landing turns the board round only while the board is still heading up the wall. A drop-in, or an air the
     * player brought down facing the flat, is already travelling downhill: turning it would fire it back up the ramp, which
     * is the bounce the owner still saw at the bottom of the wall. yawvis follows the turn over the next frames. */
    if (fromvert && cosf(yaw / DEG) * (sz < 0 ? -1.0f : 1.0f) > 0.0f) { yaw += 180.0f; while (yaw > 360) yaw -= 360; while (yaw < -360) yaw += 360; }
    /* yawvis is left alone after a vert landing, so the board swings round over the next frames instead of snapping
     * 180 degrees in one frame - the snap is what reads as being flung back at the middle. ICW lands this way. */
    board_reset(); if (!fromvert) yawvis = yaw; bank_t = ln_air ? 30 : 14; land_win = 1; rev_t = (fromvert || fabsf(sz) >= 11.5f) ? 22 : 0;
}

/* The crew starts with Tony alone. All gabagool in one of the first four levels unlocks one more skater (Junior,
 * Paulie, Chris, Vito); all four of them skating the first five levels to the results screen opens the four new
 * levels (5 Penitentiary, 6 Mountain Trail, 7 Movie Theater, 8 Leather and Lace), and once all four are open Adriana
 * (5) and Feech (6) unlock too. */
static int sk_has5(int sk) { int b = (sk - 1) * 5; return ((sk_done >> b) & 31) == 31; }
static int sk_n5(int sk) { int b = (sk - 1) * 5, n = 0; for (int i = 0; i < 5; i++) n += (sk_done >> (b + i)) & 1; return n; }
/* the new level each unlockable skater opens after finishing the first five levels */
static const char *const SK_OPENS[5] = { "", "NEW JERSEY STATE PEN", "MOUNTAIN TRAIL", "MOVIE THEATER", "LEATHER AND LACE" };
static int sk_unlocked(void)
{
    int n = 1; for (int i = 0; i < 4; i++) if (gb_full & (1 << i)) n = i + 2; if (n > 5) n = 5;
    if (sk_has5(1) && sk_has5(2) && sk_has5(3) && sk_has5(4)) n = 7;
    return n;
}
/* levels open in order: 0..3 neighbourhoods, 4 mall after all four are clean, then the four new levels: Junior opens
 * State Penitentiary (5), Paulie Mountain Trail (6), Chris Movie Theater (7), Vito Leather and Lace (8) by each skating
 * the first five levels to the results screen. WP-7.155: a skater opens his own level without waiting for the others
 * (the level list is a prefix, so the earlier new levels can be picked with it). */
static int levels_open(void)
{
    int n = CAMP_N > 0 ? CAMP_N : 1;
    if (n > 4 && (lv_full & 15) != 15) n = 4;
    if (n > 5 && !(sk_has5(1) || sk_has5(2) || sk_has5(3) || sk_has5(4))) n = 5;
    if (n > 6 && !(sk_has5(2) || sk_has5(3) || sk_has5(4))) n = 6;
    if (n > 7 && !(sk_has5(3) || sk_has5(4))) n = 7;
    if (n > 8 && !sk_has5(4)) n = 8;
    return n;
}
/* Load one save slot into the live career fields, or start an empty career for an unused slot. */
static void sv_load_slot(int i)
{
    if (i < 0 || i >= SV_SLOTS) i = 0;
    activeSlot = i; menuSlot = i;
    if (sv_ram_ok[i]) memcpy(&SV, sv_ram[i], sizeof SV);
    else { memset(&SV, 0, sizeof SV); SV.magic = SV_MAGIC_V2 + 1; SV.crc = sv_crc_of(&SV); }
    sv_st_unpack(SV.stb);
    lv_full = sv_clean_bits(); gb_full = sv_gab_bits(); ending_seen = (SV.flags >> 3) & 1;
    sk_done = SV.skdone[0] | ((u32)SV.skdone[1] << 8) | ((u32)SV.skdone[2] << 16); sk_done &= 0xFFFFF;
    if (sv_spent() > sv_earned()) memset(SVST, 0, sizeof SVST);
    { int old_sel = skater_sel; skater_sel = SV.flags & 7; if (skater_sel > 6) skater_sel = 0; if (skater_sel >= sk_unlocked()) skater_sel = 0; if (skater_sel != old_sel) look_dirty = 1; }
}
/* The cutscene ending: after Waste Management, after any run once all four levels are clean, or
 * once every level has all its gabagool (the owner's "all letters and all gabagool" save). */
static int ending_due(void)
{
    return CAMP_N >= 4 && !ending_seen && (CAMP_I == 3 || (lv_full & 15) == 15 || (gb_full & 15) == 15);
}
static Look sk_look;
static const unsigned short *const SKFACE_TAB[7] = { SKFACE_0, SKFACE_1, SKFACE_2, SKFACE_3, SKFACE_4, SKFACE_5, SKFACE_6 };
static const unsigned short *const SKPORTRAIT_TAB[7] = { SKPORTRAIT_0, SKPORTRAIT_1, SKPORTRAIT_2, SKPORTRAIT_3, SKPORTRAIT_4, SKPORTRAIT_5, SKPORTRAIT_6 };
static int sk_face_tex(int who)
{
    static int ftex[7];
    if (who < 0 || who > 6) who = 0;
    if (!ftex[who]) ftex[who] = load_tex(SKFACE_TAB[who], SKFACE_W, SKFACE_W, 1);   /* direct 16-bit texture (cached: 32 KB each) */
    return ftex[who];
}
/* Glorified Crew look: 0 Tony, 1 Junior, 2 Paulie, 3 Chris, 4 Vito. Used by the skater AND the level cut scenes,
 * so the faces in play match the faces in the dialogue cards. Hair per the owner's cut scene photos: Tony, Chris and
 * Vito have short brown hair (Tony and Vito with grey at the temples); Junior is bald with black glasses; Paulie has
 * dark swept-back hair with silver wings at the sides. */
static void crew_style(Look *lk, int who)
{
    if (who < 0 || who > 6) who = 0;
    memset(lk, 0, sizeof *lk);
    switch (who) {
    case 1: /* Junior: bald, big thick glasses, brown cardigan */
        lk->build = 1.18f; lk->height = 0.93f; lk->top = RGB15(14, 11, 8); lk->pants = RGB15(11, 11, 13); lk->boots = RGB15(8, 6, 5);
        lk->accent = RGB15(26, 26, 24); lk->skin = RGB15(28, 21, 16); lk->hair = lk->hair2 = lk->skin; lk->hairstyle = HAIR_BALD; break;
    case 2: /* Paulie: black hair on top, grey streaks at the sides, blue tracksuit */
        lk->build = 1.02f; lk->height = 0.96f; lk->top = RGB15(3, 8, 22); lk->pants = RGB15(3, 8, 22); lk->boots = RGB15(30, 30, 30);
        lk->accent = RGB15(31, 24, 4); lk->skin = RGB15(28, 21, 16); lk->hair = RGB15(3, 3, 4); lk->hair2 = RGB15(18, 18, 20); lk->hairstyle = HAIR_SHORT; break;
    case 3: /* Chris: brown hair, stubble, black leather jacket */
        lk->build = 1.12f; lk->height = 1.0f; lk->top = RGB15(3, 3, 4); lk->pants = RGB15(5, 8, 15); lk->boots = RGB15(4, 4, 5);
        lk->accent = RGB15(20, 20, 22); lk->skin = RGB15(28, 21, 16); lk->hair = lk->hair2 = RGB15(12, 8, 5); lk->hairstyle = HAIR_SHORT; lk->goatee = 1; break;
    case 4: /* Vito: big, mint pastel polo, beige slacks, gold chain, brown hair */
        lk->build = 1.58f; lk->height = 1.02f; lk->top = RGB15(20, 29, 25); lk->pants = RGB15(25, 23, 17); lk->boots = RGB15(12, 8, 5);
        lk->accent = RGB15(31, 25, 3); lk->skin = RGB15(27, 20, 15); lk->hair = lk->hair2 = RGB15(13, 9, 5); lk->hairstyle = HAIR_SHORT; break;
    case 5: /* Adriana: long brown curls with blonde highlights, red tennis outfit, white shoes (WP-7.150) */
        lk->build = 0.88f; lk->height = 0.94f; lk->fem = 1; lk->top = RGB15(31, 6, 8); lk->pants = RGB15(31, 10, 12); lk->boots = RGB15(30, 30, 30);
        lk->accent = RGB15(31, 25, 3); lk->skin = RGB15(30, 23, 18); lk->hair = RGB15(14, 8, 4); lk->hair2 = RGB15(28, 22, 10); lk->hairstyle = HAIR_LONG;
        lk->bikini = 1; lk->shorts = 1; lk->sleeveless = 1; break;
    case 6: /* Feech: older man, thick white hair, brown and charcoal clothes (WP-7.150) */
        lk->build = 1.15f; lk->height = 0.96f; lk->top = RGB15(16, 12, 8); lk->pants = RGB15(10, 10, 12); lk->boots = RGB15(7, 5, 4);
        lk->accent = RGB15(11, 8, 5); lk->skin = RGB15(27, 20, 15); lk->hair = lk->hair2 = RGB15(29, 29, 27); lk->hairstyle = HAIR_SHORT; break;
    default: /* Tony: heavy build, white polo, black slacks, brown hair, clean-shaven, gold chain */
        lk->build = 1.44f; lk->height = 0.99f; lk->top = RGB15(30, 30, 30); lk->pants = RGB15(6, 6, 9); lk->boots = RGB15(5, 5, 7);
        lk->accent = RGB15(31, 24, 4); lk->skin = RGB15(29, 22, 16); lk->hair = lk->hair2 = RGB15(14, 9, 5); lk->hairstyle = HAIR_SHORT; break;
    }
    lk->goatee = who == 3 ? 1 : 0;
    lk->face2x = 1;                     /* 128x128 photo face map: the head mesh uses the 2x texture coordinates */
    lk->faceTex = sk_face_tex(who);
}
static void set_sk_look(void)
{
    /* build_park() resets the shared display-list pool, so body lists recorded before it would be overwritten by the
     * new park and the skater would vanish. Set the look first, then record it once, after the park. */
    rec_reset();
    if (CAMP_N) crew_style(&sk_look, ending_on ? 0 : skater_sel);
    else npc_look(&sk_look, CF.sex, CF.skin, CF.hair, CF.hairc, CF.eyes, CF.beard, CF.top, CF.pants, CF.boots, CF.height, CF.build);
    build_look(&sk_look);
    skater = &sk_look;
    make_dancers(); make_walkers(); make_guards(); make_lv_npcs();
}
/* the campaign record or the free-skate park, with its rails - shared by the game and the title's attract mode */
static void load_park(void)
{
    if (CAMP_N) { select_level(CAMP_I); PK = &CUSTOM; }
    else { load_custom_park(CF.park); PK = have_custom ? &CUSTOM : &PARKS[CF.park]; }
    AX = PK->ax > 0 ? PK->ax : 18.2f; AZ = PK->az > 0 ? PK->az : 16.2f; KX = AX / 18.2f; KZ = AZ / 16.2f; lastrise = 0;
    nrl = 0; for (int i = 0; i < PK->nrail && nrl < 12; i++) rl[nrl++] = PK->rail[i];
    if (PK->qh > 0) { rl[nrl++] = (Rail){ -AX + 0.2f, -(AZ - 2.2f), AX - 0.2f, -(AZ - 2.2f), PK->qh + 0.05f, 2 }; rl[nrl++] = (Rail){ -AX + 0.2f, AZ - 2.2f, AX - 0.2f, AZ - 2.2f, PK->qh + 0.05f, 2 }; }
    xtras_setup();
    if (is_mall) {   /* the open balcony railings and the two rails at the food court end */
        rl[nrl++] = (Rail){ -8.6f, -19.0f, -8.6f, 25.8f, 4.2f, 0 }; rl[nrl++] = (Rail){ 8.6f, -19.0f, 8.6f, 25.8f, 4.2f, 0 };
        rl[nrl++] = (Rail){ -14.6f, -19.0f, -8.6f, -19.0f, 4.2f, 0 }; rl[nrl++] = (Rail){ 8.6f, -19.0f, 14.6f, -19.0f, 4.2f, 0 };
    }
    if (is_prison) {   /* the four pool coping bars (kind 2: chain them with X held at the corners) */
        rl[nrl++] = (Rail){ -18.0f, -4.0f, -2.0f, -4.0f, 0.86f, 2 }; rl[nrl++] = (Rail){ -18.0f, 8.0f, -2.0f, 8.0f, 0.86f, 2 };
        rl[nrl++] = (Rail){ -18.0f, -4.0f, -18.0f, 8.0f, 0.86f, 2 }; rl[nrl++] = (Rail){ -2.0f, -4.0f, -2.0f, 8.0f, 0.86f, 2 };
    }
    if (is_mountain) for (int i = 0; i < 8 && nrl < 16; i++) rl[nrl++] = MRAIL[i];   /* five logs and three guardrails */
    if (is_leather) {   /* the bar-top rail and the three rails round the stage */
        rl[nrl++] = (Rail){ -24.0f, -12.0f, -24.0f, 12.0f, 1.15f, 0 };
        rl[nrl++] = (Rail){ 16.0f, 0.0f, 30.0f, 0.0f, 1.20f, 0 }; rl[nrl++] = (Rail){ 16.0f, 0.0f, 16.0f, 14.0f, 1.20f, 0 }; rl[nrl++] = (Rail){ 30.0f, 0.0f, 30.0f, 14.0f, 1.20f, 0 };
    }
}
static const char *level_name(int i);
static const char *const SKN[7];
static int sv_commit_run(int *newrec_out)
{
    int li = CAMP_N ? CAMP_I : 0; if (li >= SV_LV) li = SV_LV - 1;
    int newrec = 0;
    if (CAMP_N && CAMP_I < 5 && skater_sel >= 1 && skater_sel <= 4) sk_done |= 1u << ((skater_sel - 1) * 5 + CAMP_I);   /* WP-7.150: this unlockable skater skated this level to the results */
    if (CAMP_N && CAMP_I < 4 && letters == 127 && gb_n && gb_count == gb_n) lv_full |= 1 << CAMP_I;
    if (CAMP_N && CAMP_I < 4 && gb_n && gb_count == gb_n) gb_full |= 1 << CAMP_I;      /* all gabagool: unlock a skater */
    if ((u32)score > SV.hi[li]) { SV.hi[li] = score; newrec = 1; }
    for (int i = 0; i < 3; i++) if (goal_done[i]) SV.goals[li] |= 1 << i;
    sv_save();
    if (newrec_out) *newrec_out = newrec;
    return newrec;
}
static int skate_game(void)
{
    load_park();
    build_park();
    set_sk_look();
    {   /* THPS-style soundtrack: the level songs (MUSC 2..n) play one after another; each run starts on the next one, so every song gets heard */
        /* Song 0 is the title and song 1 the menu, so the levels share 2..n. A game with one or two songs (the editor's
         * music tab can hold any number) plays those instead of going silent. */
        static int next_song = -1; int n = mus_count(), first = n > 2 ? 2 : 0, pool = n > 2 ? n - 2 : (n ? n : 1);
        if (next_song < 0) next_song = (CAMP_N ? CAMP_I : CF.park) % pool;
        mus_playlist(first, pool); mus_play(first + next_song % pool); next_song = (next_song + 1) % pool; }          /* each level has its own song; with fewer songs than levels they wrap */
    sx = PK->sx; sz = PK->sz; sy = 0; vy = 0; yaw = PK->yaw; yawvis = yaw; camyaw = yaw; spd = 0; air = 0; vert = 0; grind = -1; grab = 0; bail_t = 0; manual = 0;
    spin_acc = 0; air_last[0] = 0; call_name[0] = 0; call_pts = call_t = call_bank = 0;
    score = combo_pts = combo_n = special = letters = did_dumpster = 0; combo_str[0] = 0; msg_t = 0; timer = free_mode ? 99 * 3600 : CF.seconds * 60; best_combo = best_grind = best_manual = best_spin = gframes = mframes = 0; goal_done[0] = goal_done[1] = goal_done[2] = 0; special_on = 0;
    pitch_s = roll_s = spin = 0; board_reset(); sk_m.init = 0; crouch = 0; rev_t = bank_t = stall_t = vturn_done = 0; ln_air = 0;
    crouch_t = 0; sw = 0; air_att = 0; air_lv = lv_t = q180_t = qtap_dir = qtap_t = xfer_spine = xfer_hip = xfer_done = 0; bail_tot = 75; bail_getup = 15; cam_spd = 0;
    still_t = 0; g_last = -1; g_left = 0; man_tap = man_tap_t = up2_t = 0; hp_done = 0;
    gap_in = -1; mall_drop = 0; ivy_t = 0; walkers_reset(); shoppers_reset(); patrons_reset(); gb_place(); cb_place(); map_build(); menu_arm = 0;
    say("GO! SKATE!");
    int overtime = 0;
    /* THPS: when the clock hits zero the run ends once the combo in progress lands (or bails), not in mid-air (cap 10 s) */
    while (timer > 0 || ((air || grind >= 0 || manual || bail_t || (combo_n && bank_t)) && overtime < 600)) {
        frame++; if (timer > 0) { if (--timer == 0 && (air || grind >= 0 || manual || combo_n)) say("TIME UP - FINISH IT"); } else overtime++;
        input_scan();
        u32 kd = keys_down(), kh = keys_held(), ku = keysUp();
        if (ivy_t > 0) {                             /* poison ivy: random buttons press themselves for 30 frames */
            ivy_t--; u32 rv = rh((u32)frame * 2654435761u + 7u);
            static const u32 IB[8] = { KEY_B, KEY_Y, KEY_A, KEY_X, KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT };
            for (int q = 0; q < 2; q++) { u32 bt = IB[(rv >> (q * 5)) & 7]; kd |= bt & ~kh; kh |= bt; }
        }
                if (kd & KEY_START) {                                    /* THPS pause: START resumes, SELECT ends the run, menu has SAVE GAME and RETURN TO MENU */
            sfx_stop_loop();
            char pb[80], pmsg[40] = ""; int psel = 0, pdirty = 1, pact = 0;
            for (;;) {
                if (pdirty) {
                    pdirty = 0;
                    fill_rect(fb, 0, 0, 256, 192, RGB15(2, 2, 6)); fill_rect(fb, 0, 0, 256, 20, RGB15(31, 27, 4));
                    draw_text_c(fb, font_big_bin, 128, 12, "PAUSED", RGB15(2, 2, 6));
                    sprintf(pb, "LEVEL %d  TIME %d:%02d  SCORE %d", CAMP_N ? CAMP_I + 1 : 1, timer / 3600, (timer / 60) % 60, score);
                    draw_text_c(fb, font_ui_bin, 128, 28, pb, RGB15(28, 28, 31));
                    sprintf(pb, "BEST COMBO %d TRICKS  MAX SPIN %d", best_combo, best_spin * 180);
                    draw_text_c(fb, font_ui_bin, 128, 40, pb, RGB15(26, 28, 31));
                    sprintf(pb, "GRIND %d  MANUAL %d  SPECIAL %d%%", best_grind, best_manual, special);
                    draw_text_c(fb, font_ui_bin, 128, 52, pb, RGB15(26, 28, 31));
                    sprintf(pb, "LET %d/7  GAB %d/%d  CASH %d/%d", sv_bits(letters), gb_count, gb_n, cb_count, cb_n);
                    draw_text_c(fb, font_ui_bin, 128, 64, pb, RGB15(12, 31, 16));
                    for (int i = 0; i < 3; i++) { char gl[64]; strcpy(gl, PK->goal[i].type == 0 ? "SCORE GOAL" : PK->goal[i].text); fitw(gl, 210, font_ui_bin); sprintf(pb, "%s %s", goal_done[i] ? "[X]" : "[ ]", gl); draw_text_c(fb, font_ui_bin, 128, 78 + i * 10, pb, goal_done[i] ? RGB15(10, 31, 12) : RGB15(22, 22, 28)); }
                    for (int i = 0; i < 4; i++) {
                        int y0 = 106 + i * 19;
                        fill_rect(fb, 34, y0 - 3, 222, y0 + 13, i == psel ? RGB15(26, 20, 4) : RGB15(8, 8, 14));
                        if (i == psel) { fill_rect(fb, 34, y0 - 3, 222, y0 - 2, RGB15(31, 27, 10)); fill_rect(fb, 34, y0 + 12, 222, y0 + 13, RGB15(16, 12, 2)); }
                        draw_text_c(fb, font_big_bin, 128, y0, i == 0 ? "RESUME" : i == 1 ? "SAVE GAME" : i == 2 ? "END RUN" : "RETURN TO MENU", i == psel ? RGB15(31, 27, 4) : RGB15(24, 26, 31));
                    }
                    if (pmsg[0]) draw_text_c(fb, font_ui_bin, 128, 180, pmsg, RGB15(10, 31, 12));
                    else draw_text_c(fb, font_ui_bin, 128, 180, "A SELECT   START: RESUME   SELECT: END RUN", RGB15(20, 22, 28));
                }
                skate_draw(); swiWaitForVBlank(); input_scan(); u32 pk = keys_down(); int dosave = 0, pbreak = 0;
                if (pk & KEY_UP) { psel = (psel + 3) % 4; pdirty = 1; }
                if (pk & KEY_DOWN) { psel = (psel + 1) % 4; pdirty = 1; }
                if (pk & KEY_A) {
                    if (psel == 1) dosave = 1;
                    else { pact = psel == 0 ? 1 : psel == 2 ? 2 : 3; pbreak = 1; }
                }
                if (pk & KEY_START) { pact = 1; pbreak = 1; }
                if (pk & KEY_SELECT) { pact = 2; pbreak = 1; }
                if (pk & KEY_B) { pact = 1; pbreak = 1; }
                if (pk & KEY_TOUCH) { touchPosition tp; touch_get(&tp); for (int i = 0; i < 4; i++) { int y0 = 106 + i * 19; if (tp.px >= 34 && tp.px < 222 && tp.py >= y0 - 3 && tp.py < y0 + 13) { psel = i; if (i == 1) dosave = 1; else { pact = i == 0 ? 1 : i == 2 ? 2 : 3; pbreak = 1; } break; } } }
                if (pbreak) break;
                if (dosave) {
                    if (free_mode) strcpy(pmsg, "FREE SKATE - NOT SAVED");
                    else {
                        sv_commit_run(0);
                        if (sv_ok) sprintf(pmsg, "SAVED TO SLOT %d", activeSlot + 1);
                        else strcpy(pmsg, "SAVED THIS RUN ONLY");
                    }
                    pdirty = 1;
                }
            }
            if (pact == 2) break;                                    /* END RUN: results, then the next level or ending */
            if (pact == 3) { sfx_stop_loop(); if (!free_mode) sv_commit_run(0); return 2; }   /* RETURN TO MENU: save and back to the slot picker */
            skate_hud(); continue;
        }
        if (combo_n == 0 && special > 0 && special < 100 && ++sp_drain >= 20) { sp_drain = 0; special--; }   /* an idle special meter drains slowly */
        if (msg_t) msg_t--; if (call_t) call_t--; if (mflat_t) mflat_t--;
        if (menu_arm) menu_arm--;
        if (rev_t) rev_t--; if (land_t) land_t--;
        if (bank_t && !air && grind < 0 && !manual && !bail_t && --bank_t == 0) bank();      /* the combo stays alive for a moment after a landing: revert, manual or another trick keeps adding to it */
        if (kd & KEY_TOUCH) {                                   /* touch buttons on the bottom screen */
            touchPosition tp; touch_get(&tp);
            if (tp.px >= BT_X0 && tp.px <= BT_X1 && tp.py >= BT_TY0 && tp.py <= BT_TY1) { tricks_screen(); menu_arm = 0; skate_hud(); }
            else if (tp.px >= BT_X0 && tp.px <= BT_X1 && tp.py >= BT_MY0 && tp.py <= BT_MY1) { if (menu_arm) { sfx_stop_loop(); return 2; } menu_arm = 150; skate_hud(); }
            else if (!touch_cd) {   /* the lower screen above / around the buttons: the three touch specials of the move book */
                const Trick *tt = trick_nth(TT_TOUCH, tp.py > 128 ? 0 : tp.py >= 64 ? 1 : 2);
                if (tt) { add_trick(tt->name, tt->pts); touch_cd = 30; }
            }
        }
        if (touch_cd) touch_cd--;
        sfx_loop(!air && grind < 0 && !bail_t && !manual, grind >= 0 && !bail_t, spd);
        int dirx = (kh & KEY_RIGHT) ? 1 : (kh & KEY_LEFT) ? -1 : 0;
        int diry = (kh & KEY_UP) ? 1 : (kh & KEY_DOWN) ? -1 : 0, manual_start = 0;
        { int dnow = (kd & KEY_UP) ? 1 : (kd & KEY_DOWN) ? 2 : (kd & KEY_LEFT) ? 3 : (kd & KEY_RIGHT) ? 4 : 0;   /* the last two pad presses, for the special sequences */
          if (seq_t) seq_t--; if (dnow) { seq_b = seq_a; seq_a = dnow; seq_t = 40; } }
        for (int i = 0; i < 3; i++) { float d = bt[i] - bc[i]; float st = (36.0f + (lv_t ? 30.0f * CF.air_ctl : 0.0f)) * CF.trick_speed; bc[i] += d > st ? st : d < -st ? -st : d; }
        if (bail_t) {
            if (kd & K_OLLIE) add_misc(19);   /* FREAK OUT in the frames after a bail */
            bx_w += bvx; bz_w += bvz; by_w += bvy; bvy -= 0.012f; if (by_w < 0.1f) { by_w = 0.1f; bvy = 0; bvx *= 0.9f; bvz *= 0.9f; bspin *= 0.9f; }
            if (--bail_t == 0) { { int pi = in_pit(sx, sz); if (pi) { sx = XG[pi - 1].rx; sz = XG[pi - 1].rz; } } say(""); sy = 0; spd = 0; air = 0; vy = 0; board_reset(); pitch_s = roll_s = 0; }
        }
        else if (grind >= 0) {
            const Rail *r = &RAILS[grind];
            float len = sqrtf((r->x1 - r->x0) * (r->x1 - r->x0) + (r->z1 - r->z0) * (r->z1 - r->z0));
            if (IS_RAIL(gtype)) { gpos += gdir * (spd < 0.1f ? 0.1f : spd); spd *= 0.9992f; if (spd < 0.08f) spd = 0.08f; } else { stall_t++; spd = 0; }   /* rails bleed a little speed */
            /* Three separate meters, as in Proving Ground: a rail, a lip and a manual each keep their own balance and
             * their own stat, so one can be strong and another weak on the same character. The lip used to share the
             * rail meter, so the two wobbled together and no stat could tell them apart. */
            if (IS_LIP(gtype)) { lvel = lvel * 0.9f + (rand() % 200 - 100) * 0.000008f * CF.balance + lbal * 0.0004f + (stall_t > 10 ? dirx : 0) * 0.004f * (1.0f + 0.10f * SVST[6]); lbal += lvel; }
            else { gvel = gvel * 0.88f + (rand() % 200 - 100) * 0.000004f * CF.balance + gbal * 0.0006f + dirx * 0.0014f * (gdir < 0 ? -1 : 1) * (1.0f + 0.10f * SVST[5]); gbal += gvel; }
            combo_pts += IS_LIP(gtype) ? 7 : 4; grind_mult = 1;
            float t = gpos / len;
            sx = r->x0 + (r->x1 - r->x0) * t; sz = r->z0 + (r->z1 - r->z0) * t; sy = r->h + sbase(sz);
            if (special_on) special_on--;
            /* UP / DOWN on a rail steps to the next grind instead of waiting to come off it: 50-50, nose, 5-0, boardslide, ... */
                            if (gtype < 15 && (kd & KEY_UP)) { gtype = (gtype + 1) % 15; add_trick(gname(gtype), gpts(gtype)); }
                else if (gtype < 15 && (kd & KEY_DOWN)) { gtype = (gtype + 14) % 15; add_trick(gname(gtype), gpts(gtype)); }
                else if (gtype == 1 && special >= 100 && seq_t && seq_b == 2 && seq_a == 4 && (kd & KEY_X)) { special = 0; add_trick("5-0 OVERTURN", 1000); }   /* DOWN, RIGHT + X, on a 5-0 */
                else if (special >= 100 && seq_t && seq_b == 3 && seq_a == 4 && (kd & KEY_X)) { special = 0; special_on = 40; add_trick("BADA BING SLIDE", 1100); }   /* LEFT, RIGHT + X */
                else if (kd & (KEY_X | K_GRAB)) {                            /* X or A twice on the rail or the lip: move on to the next trick in that family, as the owner listed */
                    if (gtap_t) {
                        if (IS_LIP(gtype)) { gtype = LIP_SET + (gtype - LIP_SET + 1) % LIP_COUNT; stall_t = 0; hp_done = 0; lbal = 0; lvel = 0; }
                        else { gtype = (gtype + 1) % 15; gbal = 0; gvel = 0; }
                        add_trick(gname(gtype), gpts(gtype));
                    }
                    gtap_t = 16;
                }
            if (gtap_t) gtap_t--;
            if (IS_LIP(gtype)) {                            /* lip trick: hold the balance; A, or the time running out, drops in */
                if ((kd & K_GRAB) && !hp_done) { int old = gtype; gtype = LIP_SET + 5; lbal = 0; lvel = 0; hp_done = 1; if (old != LIP_SET + 5) add_trick(gname(LIP_SET + 5), gpts(LIP_SET + 5)); }   /* A in a stall: switch to the handplant pose */
                if (fabsf(lbal) > 1.3f + 0.09f * SVST[6]) bail();   /* LIP BALANCE holds the pose: 1.3 now, 1.75 at five points */
                else if ((ku & K_OLLIE) || (kd & K_OLLIE) || (kd & KEY_X) || stall_t >= 40) { grind = -1; air = 1; vert = 1; vturn_done = 1; air_t = 0; vy = 0.03f; spin = 0; spd = 0.09f; yaw = sz > 0 ? 180.0f : 0.0f; yawvis = yaw; sz = sz > 0 ? AZ - 2.3f : -(AZ - 2.3f); vz_air = sz > 0 ? -0.02f : 0.02f; add_misc(2); still_t = 20; }   /* ACID DROP */
            }
            else if (fabsf(gbal) > 1.8f + 0.09f * SVST[5]) bail();   /* RAIL BALANCE: 1.8 now, 2.25 at five points */
            else if (IS_RAIL(gtype) && (kd & K_FLIP)) {                   /* flip out of the grind: keep rolling the way the rail runs */
                grind = -1; air = 1; air_t = 0; vy = 0.16f; spin = 0; vert = 0; spd = spd < 0.1f ? 0.1f : spd; yawvis = yaw; board_reset(); ln_air = 1;
                if (dirx) { bt[1] = 360 * dirx; add_trick("GRIND SHOVE-IT OUT", 120); } else { bt[2] = 360; add_trick("GRIND KICKFLIP OUT", 140); }
            }
            else if (r->kind == 2 && (kh & KEY_X) && (t <= 0.0f || t >= 1.0f)) {   /* pool coping: hold X at the end to chain onto the next coping bar */
                int best = -1; float bd = 0.85f * 0.85f;
                for (int ri = 0; ri < NRAIL && ri < nrl; ri++) { const Rail *o = &RAILS[ri]; if (o->kind != 2 || ri == grind) continue;
                    float d0x = o->x0 - sx, d0z = o->z0 - sz, d1x = o->x1 - sx, d1z = o->z1 - sz, d0 = d0x * d0x + d0z * d0z, d1 = d1x * d1x + d1z * d1z, dm = d0 < d1 ? d0 : d1;
                    if (dm < bd) { bd = dm; best = ri; }
                }
                if (best >= 0) {
                    const Rail *o = &RAILS[best]; float orx = o->x1 - o->x0, orz = o->z1 - o->z0, olen = sqrtf(orx * orx + orz * orz);
                    float d0x = o->x0 - sx, d0z = o->z0 - sz, d1x = o->x1 - sx, d1z = o->z1 - sz;
                    grind = best; gpos = (d0x * d0x + d0z * d0z) < (d1x * d1x + d1z * d1z) ? 0 : (olen > 0.05f ? olen - 0.02f : 0);
                    gbal = 0; gvel = 0; lbal = 0; lvel = 0; stall_t = 0; g_last = -1; g_left = 0;
                    gdir = 1; if (gtype >= LIP_SET) gtype = 0;
                    yaw = atan2f(orx, orz) * DEG; yawvis = yaw;
                } else { grind = -1; air = 1; air_t = 0; vy = 0; vert = 0; yawvis = yaw; ln_air = 1; }
            }
            else if (t < 0 || t > 1 || (ku & K_OLLIE) || (kd & K_OLLIE)) {
                int pop = ((ku | kd) & K_OLLIE) != 0;
                grind = -1; air = 1; air_t = 0; vy = pop ? 0.16f : 0.08f; spin = 0; vert = 0; yawvis = yaw; ln_air = 1;   /* out of the grind the combo stays open: flip, grab or manual from here */
                if (pop) { add_trick("GRIND OLLIE OUT", 40); }
                if (r->kind == 2) {                                          /* off the coping: back into the ramp, not out over the deck */
                    float sg = sz < 0 ? -1.0f : 1.0f; vert = 1; vturn_done = 1; sz = sg * (AZ - 2.3f); vy = pop ? 0.09f : 0.02f;
                    yaw = sg > 0 ? 180.0f : 0.0f; yawvis = yaw; spd = spd < 0.07f ? 0.07f : spd; vz_air = -sg * 0.02f; still_t = 20;
                }
            }
        } else {
            if (!air) {
                // ----- on the ground / ramp surface
                float gx, gz; float gy = surf(sx, sz, &gx, &gz);
                sy = gy; { int wi = xw_at(sx, sz); if (wi >= 0 && XW[wi].esc) sz += XW[wi].esc * 0.045f; }      /* escalators carry you */
                if (is_mountain) for (int q = 0; q < 3; q++) if (sx > IVY[q][0] && sx < IVY[q][2] && sz > IVY[q][1] && sz < IVY[q][3]) { if (ivy_t <= 0) say("POISON IVY!"); ivy_t = 30; spd *= 0.90f; }
                /* Turn rate: 1.76 degrees a frame. Measured on Proving Ground by holding the left d-pad while rolling at the
                 * top speed and reading the heading of travel off the two 16.16 position words: a steady 1.756 degrees a
                 * frame with the speed unchanged. It was 3.2 here, nearly twice as quick as the reference. */
                if (!manual) yaw -= dirx * CF.turn_rate; yawvis += (yaw - yawvis) * 0.5f;
                int onramp = PK->qh > 0 && fabsf(sz) >= AZ - 4.2f && fabsf(sz) < AZ - 2.2f;     // the curved transition (the deck behind it is flat)
                /* manual: tap UP then DOWN (nose manual: DOWN then UP); a second UP tap arms the boneless.
                 * The owner could not make one on a slow D-pad, so the window is 36 frames (0.6 s) and the second
                 * direction counts while it is still held, not only on the press. */
                { int tap = (kd & KEY_UP) ? 1 : (kd & KEY_DOWN) ? -1 : 0; if (man_tap_t) man_tap_t--; if (up2_t) up2_t--;
                  /* The owner could not get a manual to start. The chain is now a full second long, the second direction
                   * counts on its press AND while it is held, a slow roll is enough, and the bottom of a ramp does not
                   * refuse it either. UP then DOWN is a manual, DOWN then UP a nose manual. */
                  if (tap) {
                      if (tap == 1 && man_tap == 1 && man_tap_t) up2_t = 18;                /* UP, UP: boneless */
                      if (!manual && man_tap_t && man_tap == -tap && spd > 0.008f) manual_start = tap > 0 ? -1 : 1;
                      man_tap = tap; man_tap_t = 60;
                  } else if (!manual && man_tap_t && diry && man_tap == -diry && spd > 0.008f) manual_start = diry > 0 ? -1 : 1;
                  else manual_start = 0; }
                if (manual_start || manual) {                               /* a manual lasts until you ollie out or lose the balance */
                    if (!manual && spd > 0.008f && manual_start) { manual = manual_start; mbal = 0; mvel = 0; bank_t = 0; land_win = 0; man_btn = 0; man_btn_t = 0; hold_t = 0;
                        { const Trick *mt = trick_nth(TT_MANUAL, manual > 0 ? 0 : 1); if (mt) add_trick(mt->name, mt->pts); } }
                    if (manual) {                                                          /* forgiving balance: weak drift, damped, a wide safe zone; up / down steer it back */
                        mvel += (rand() % 200 - 100) * 0.000006f * CF.balance + mbal * 0.0005f - diry * manual * (0.0011f + 0.00012f * SVST[7]) + dirx * 0.0004f;   /* MANUAL BALANCE: the stat makes the correction stronger */
                        mvel *= 0.94f; mbal += mvel; if (!diry) mbal *= 0.995f; combo_pts += 2;
                        if (++hold_t == 60) { const Trick *ht = trick_nth(TT_MISC, 20); if (ht) add_trick(ht->name, ht->pts); }   /* HOLD: one second in the manual */
                        if (special >= 100 && seq_t && seq_b == 1 && seq_a == 2 && (kd & KEY_X)) { special = 0; add_trick("1-2-3-4 MANUAL", 800); }   /* UP, DOWN + X */
                        else {
                            /* The ten flatland rows of the move book. Each is a key combo inside a manual; the first five are the
                             * old ones, the last five are new, and every name and number comes from the table. */
                            int fc = -1;
                            if ((kd & KEY_X) && (kh & KEY_L)) fc = 7; else if ((kd & KEY_L) && (kh & K_GRIND)) fc = 7;
                            else if ((kd & KEY_X) && (kh & KEY_R)) fc = 9; else if ((kd & KEY_R) && (kh & K_GRIND)) fc = 9;
                            else if ((kd & K_FLIP) && (kh & KEY_L)) fc = 6; else if ((kd & KEY_L) && (kh & K_FLIP)) fc = 6;
                            else if ((kd & K_FLIP) && (kh & KEY_R)) fc = 8; else if ((kd & KEY_R) && (kh & K_FLIP)) fc = 8;
                            else if ((kd & K_FLIP) && (kh & KEY_X)) fc = 4; else if ((kd & KEY_X) && (kh & K_FLIP)) fc = 4;
                            else if ((kd & K_FLIP) && (kh & K_OLLIE)) fc = 0; else if ((kd & K_OLLIE) && (kh & K_FLIP)) fc = 0;
                            else if ((kd & KEY_X) && (kh & K_GRAB)) fc = 5; else if ((kd & K_GRAB) && (kh & KEY_X)) fc = 5;
                            if (fc >= 0) { const Trick *ft = trick_nth(TT_FLAT, fc); if (ft) { add_trick(ft->name, ft->pts); mflat_t = 30; mflat_kind = fc; } }
                            else { int mb = (kd & KEY_X) ? 1 : (kd & K_GRAB) ? 2 : (kd & K_FLIP) ? 3 : 0;
                                if (mb) { if (mb == man_btn && man_btn_t) { const Trick *ft = trick_nth(TT_FLAT, mb); if (ft) { add_trick(ft->name, ft->pts); mflat_t = 30; mflat_kind = mb; } }
                                    man_btn = mb; man_btn_t = 16; } }
                        }
                        if (man_btn_t) man_btn_t--;
                        if (fabsf(mbal) > 1.25f + 0.09f * SVST[7]) { bail(); }   /* MANUAL BALANCE: 1.25 now, 1.70 at five points */
                    } else hold_t = 0;
                }   /* off the manual: a moment to ollie or manual again before it banks */
                float cbonus = 0;
                if (!bail_t) {
                    float scap = (CF.cap + SVST[0] * 0.005f) * (special >= 100 ? 1.12f : 1.0f);
                    if (manual) { spd -= 0.0008f; if (spd < 0.02f) spd = 0.02f; }   /* manuals bleed a little speed */
                    else if (kh & KEY_DOWN) spd -= 0.006f;
                    else if (spd < scap && !onramp) spd += 0.0085f * CF.push_pow;   /* auto-roll; a full special meter boosts the stats */
                    if (!manual && (kh & KEY_UP) && !onramp && spd < scap) spd += 0.006f * CF.push_pow;   /* UP pushes: the move page says so */
                    if (spd < 0) spd = 0;
                    { int hb = (kh & K_OLLIE) != 0; if (hb) { if (crouch_t < 30) crouch_t++; } else if (!(ku & K_OLLIE)) crouch_t = 0;
                      crouch = hb && !manual; }
                    cbonus = 0.020f * (crouch_t > 30 ? 30 : crouch_t) / 30.0f;   /* longer crouch: higher ollie */
                    if (crouch && !onramp && spd < (CF.cap + SVST[0] * 0.005f) * CF.tuck) spd += 0.004f * CF.push_pow;   /* crouched: tuck and pick up speed */
                    if (!onramp && spd > CF.cap + SVST[0] * 0.005f) spd -= 0.0015f;   /* the speed a pump builds on the wall bleeds off on the flat, slowly, so a line carries it into the next ramp */
                    /* Table misc moves that start on the ground. */
                    if (!manual) {
                        if ((kd & K_OLLIE) && spd < 0.06f) { if (kh & KEY_LEFT) add_misc(6); else if (kh & KEY_RIGHT) add_misc(7); }   /* NOSE PIVOT / PIVOT */
                        if ((kd & K_GRAB) && (kh & KEY_DOWN)) add_misc(16);                                                        /* AGGRO KICK */
                        if (kd & K_OLLIE) { float egx, egz; float eg = surf(sx + sinf(yaw / DEG) * 0.9f, sz + cosf(yaw / DEG) * 0.9f, &egx, &egz);
                            if (sy - eg > 0.14f) add_misc(18);                                                                       /* BANK DROP at an edge */
                            surf(sx, sz, &egx, &egz); if (fabsf(egx) + fabsf(egz) > 0.06f) { if (bk_tap_t) add_misc(15); else add_misc(14); bk_tap_t = 30; } }   /* ROLL on a bank */
                    }
                    if (bk_tap_t) bk_tap_t--;
                    if (onramp) {                                                  // gravity on the transition: climbing sheds speed, rolling down gains it, crouching pumps it
                        float up = cosf(yaw / DEG) * (sz < 0 ? -1.0f : 1.0f), sl = fabsf(gz); if (sl > 1.2f) sl = 1.2f;
                        float fu = fabsf(up) + 0.3f; if (fu > 1) fu = 1;
                        /* The wall gives back most of what it takes, the way the reference pipe carries the board. Measured before
                         * this line: a 0.06, 0.10, 0.13 and 0.16 run-up all reached the lip at 0.092-0.101, so every vert air was
                         * the same height and none cleared the coping. A flat boost overshot the other way (every entry reached
                         * 0.155, a 1.3 m air however slow the run-up), so the climb costs 40 per cent of the old price instead:
                         * the speed at the lip now tracks the run-up, and a pump still adds on top. */
                        /* The owner: "I don't want my momentum to stay the same or slow down when I go up the
                         * ramps." The climb no longer takes speed off the board: a plain roll-up keeps what it
                         * came in with, the pump builds more, and the way down adds, so a wall-to-wall line keeps
                         * earning bigger airs. */
                        if (up <= 0) spd += (0.0005f + 0.0014f * sl) * fu;
                        if (crouch) spd += up > 0 ? CF.pump : CF.pump * 0.43f;  /* pump: crouch on the way up a transition and let it out at the lip, the way a halfpipe gains height; a crouch on the way down adds a little too, so a wall-to-wall run gains speed */
                        if (spd > 0.44f) spd = 0.44f;          /* a pumped wall run carries more speed than a street run */
                    }
                    /* out of speed on the ramp: the board rolls back down. yawvis is not snapped, so it swings round
                     * over the next frames - the one-frame 180 is the last way the ramp read as a bounce at the middle. */
                    if (onramp && spd < 0.012f && !manual) { yaw = sz > 0 ? 180 : 0; spd = 0.05f; }
                    if ((kd & KEY_R) && rev_t > 0 && !manual) { rev_t = 0; land_win = 0; add_misc(5); spd = spd < 0.08f ? 0.08f : spd * 0.96f; yawvis += 360; bank_t = 18; ln_air = 1; sfx_noise(1800, 50); }   /* revert slows a little, as in the DS reference */
                    if (ku & K_OLLIE && manual) { manual = 0; bank_t = 45; air = 1; air_t = 0; vy = CF.pop + SVST[1] * 0.004f + spd * 0.09f + cbonus; spin = 0; crouch = 0; crouch_t = 0; yawvis = yaw; board_reset(); ln_air = 1; was_manual = 1; add_trick("MANUAL OLLIE", 80); }
                    if (ku & K_OLLIE && !manual && !air) { if (bank_t && combo_n && land_win && !ln_air) bank();   /* landed plain: an ollie starts a new combo. Out of a grind, manual or revert the line carries on (THPS) */
                        sfx_noise(2600, 60); air = 1; air_t = 0; vy = CF.pop + SVST[1] * 0.004f + spd * 0.09f + cbonus; spin = 0; crouch = 0; crouch_t = 0; yawvis = yaw; board_reset();
                        if (kh & KEY_L) { vy *= 0.93f; add_trick("NOLLIE", 30); sw = 1; }                 /* L: switch / nollie */
                        else if (up2_t) { vy *= 1.06f; add_misc(0); }               /* UP, UP, then release B: BONELESS */
                        else if (kh & KEY_UP) { vy *= 0.93f; add_misc(1); }        /* UP, then release B: NO COMPLY */
                        else add_trick("OLLIE", 10);
                        /* A WALLIE at the wall used to mirror the heading (yaw = -yaw): an ollie there fired the board
                         * straight back at the middle of the level, and since the wall now holds the board in place the
                         * player could trigger it on every jump at the wall - the owner's "it shoots you towards the
                         * middle", worse than before. The board turns along the wall and keeps its speed, the same rule
                         * the wall ride uses. Measured: at x -16.9 heading 270 the board used to come out at -270 and run
                         * 1.4 m into the level; now it runs with the wall. */
                        if (fabsf(sx) > AX - 2.0f && sx * sinf(yaw / DEG) > 0 && spd > 0.06f) { yaw = cosf(yaw / DEG) >= 0 ? 0.0f : 180.0f; yawvis = yaw; add_trick("WALLIE", 120); } }
                    {   /* PED PROPS: Y on the ground next to a walker (this frame is a prop throw, not a flip) */
                        int ped_near = 0;
                        if (CAMP_N && CAMP_I == 2) {
                            for (int k = 0; k < DANCER_N; k++) { float ddx = DN[k].x - sx, ddz = DN[k].z - sz; if (ddx * ddx + ddz * ddz < 1.5f) ped_near = 1; }
                        }
                        if (ped_near && (kd & K_FLIP)) add_misc(22);
                    if ((kd & K_FLIP) && !manual && spd > 0.04f && !ped_near) {                         // flat ground flip: pop and flip together
                        if (bank_t && combo_n && land_win) bank();
                        air = 1; air_t = 0; vy = CF.pop + spd * 0.09f + cbonus; spin = 0; crouch = 0; crouch_t = 0; yawvis = yaw; board_reset();   /* same measured pop as the ollie, with the crouch charge */
                        { const Trick *ft = flip_trick(dirx, diry, kh);
                          if (ft->axis == 1) bt[2] = ft->deg; else if (ft->axis == 2) bt[1] = ft->deg;
                          else if (ft->axis == 3) { bt[2] = ft->deg; bt[1] = ft->deg / 2; } else if (ft->axis == 4) bt[0] = ft->deg;
                          add_trick(ft->name, ft->pts); flip_kind = ft->pose; snprintf(air_last, sizeof air_last, "%s", ft->name); }
                        flip_t = 0; flip_n = 1;   /* the legs play this trick from the first air frame, and the air's first flip is spent */
                    }
                    }
                    if ((kd & KEY_X) && try_grind(kh, dirx, 0)) {}
                    {   /* ramp launch: rolling up a ramp the ground rises every frame; when the surface stops rising (the lip, or the apex
                         * of a spine) that rise rate carries into the air with a little pop on top, so a kicker throws the skater up and
                         * forward in proportion to speed and slope, whichever way it is hit */
                        float ax_ = sinf(yaw / DEG), az_ = cosf(yaw / DEG), q0x, q0z;
                        float g1 = surf(sx + ax_ * spd, sz + az_ * spd, &q0x, &q0z), rise = g1 - gy;
                        if (!onramp && !(PK->qh > 0 && fabsf(sz) >= AZ - 2.4f) && spd > 0.06f && gy > 0.12f && rise < 0.002f && lastrise > 0.008f) {
                            /* The lip gives height first. The old launch added only a little vy, so the run-up carried the board
                             * low across the park towards the middle: the owner saw a ramp "push him forward". A wedge now uses
                             * its own launch value (XWedge.lv), and every ramp lip rises at least 0.14 (about 0.9 m of air). */
                            /* Measured off a real quarter pipe, not built up out of the ollie. In Proving Ground's SPINE
                             * TRANSFER lesson the board leaves the lip with exactly the vertical speed the surface was
                             * already giving it: on the frame it left, `obj+0xa4` rose 2725/65536 = 0.042 units a frame;
                             * a slower arrival gave 0.007. There is no pop on top - a flat ollie leaves at 0.101, more
                             * than twice the faster lip - and the height of a vert air comes from the ramp carrying the
                             * board up: the peak was 3.62 units above the floor of a 3.4 unit pipe, while the air above
                             * the lip itself was only 0.17. Our old line added a pop and 2.6x the rise on top and capped it
                             * at 0.3, which against this gravity threw the board 7.7 m up - the ramp the owner called too
                             * strong. Now the lip gives back only the surface's own rise. */
                            int wi = xw_at(sx, sz);
                            air = 1; air_t = 0; vy = lastrise;
                            /* A quarter pipe's lip is a wall, and a wall turns the board's speed straight up (the
                             * reference's 49 degree rule). The rise rate alone is only the shallow last face of
                             * the wall, about 0.042 at the measured arrival, which gave a 13-frame air: too short
                             * for the 540, 720 and 900 the owner asked for. The speed the board brings to the lip
                             * now makes the air, up to the same 0.19 the ICW skater uses. */
                            if (spd * 0.85f > vy) vy = spd * 0.85f;
                            if (wi >= 0 && XW[wi].lv) { float lv = XW[wi].lv / 100.0f * (0.75f + 3.0f * spd); if (lv > vy) vy = lv; }   /* a level's wedge is its own authored kicker, not a measured lip */
                            if (ku & K_OLLIE) vy += CF.pop * 0.55f;   /* release B at any ramp lip: extra height */
                            if (vy > 0.19f) vy = 0.19f;
                            spd *= 0.88f; spin = 0; crouch = 0; crouch_t = 0; yawvis = yaw; board_reset(); air_att = 0; air_lv = lv_t = q180_t = qtap_dir = qtap_t = 0;
                            sfx_noise(2600, 60); add_trick("AIR", 25);
                            xfer_spine = xfer_hip = xfer_done = 0;
                            if (kh & K_OLLIE) { for (int ri = 0; ri < PK->nramp; ri++) { const Ramp *rr = &PK->ramp[ri]; if (rr->kind == 0 && fabsf(sx - rr->x) < rr->hw + 0.6f && fabsf(sz - rr->z) < rr->hd + 0.6f) { xfer_spine = 1; break; } } }   /* over a spine: press R in the air to transfer */
                        }
                        lastrise = rise > 0 ? (rise > 0.07f ? 0.07f : rise) : 0;
                    }
                    /* A drop-off launches the board forward and up. Never on the deck behind a quarter pipe: the dedicated
                     * drop-in below is the smooth way into the ramp, and this test used to fire first and throw the board
                     * out over the flat, which is the bounce out of the bottom of the ramp. */
                    { float fx2 = sinf(yaw / DEG), fz2 = cosf(yaw / DEG), g2x, g2z; float ng = surf(sx + fx2 * spd * 2, sz + fz2 * spd * 2, &g2x, &g2z); if (!onramp && !(PK->qh > 0 && fabsf(sz) >= AZ - 2.2f) && spd > 0.07f && gy - ng > 0.14f && !air) { air = 1; air_t = 0; vy = 0.06f + spd * 0.3f; { int wi = xw_at(sx, sz); if (wi >= 0 && XW[wi].lv) vy = XW[wi].lv / 100.0f * (0.75f + 3.0f * spd); } if (ku & K_OLLIE) vy += CF.pop * 0.55f; if (vy > 0.3f) vy = 0.3f; spin = 0; crouch_t = 0; yawvis = yaw; board_reset(); air_att = 0; air_lv = lv_t = q180_t = qtap_dir = qtap_t = 0; } }
                }
            } else {
                lastrise = 0;
                // ----- in the air
                air_t++;
                if (air_t == 1) { bflip_n = 0; spin_acc = 0; air_att = 0; air_lv = 0; lv_t = 0; q180_t = 0; qtap_dir = 0; qtap_t = 0; }   /* a new air: body flips, spin rate and attitude start again */
                if (air_t == 1 && is_mall && sy > 2.4f) mall_drop = 1;   /* left the upper floor on this air: a drop to the lower floor is the BALCONY GAP */
                if (wr_t > 0) {                                                                  /* wall ride: cling to the arena wall and slide along it, then kick off */
                    if (!natas_done && ((kd & KEY_L) || (kd & KEY_R))) { natas_done = 1; add_misc(4); }   /* NATAS SPIN: turn on the wall */
                    wr_t--; dirx = 0; vy = 0.0115f; spd = spd < 0.09f ? 0.09f : spd; combo_pts += 5; yaw = wr_yaw; yawvis = yaw; spin = 0;
                    /* Off the wall the board keeps running along it. The old line turned it to +-90 degrees, which pointed
                     * it at the middle of the level and fired it there - the third way a wall threw the skater in. */
                    if (wr_t == 0 || (ku & K_OLLIE)) { if ((ku & K_OLLIE) && wr_t > 0) add_trick("WALLIE", 120); wr_t = 0; yaw = wr_yaw; yawvis = yaw; vy = 0.13f; spd = 0.1f; }   /* B off the wall: wallie */
                }
                { int sdir = (kh & KEY_RIGHT) ? 1 : (kh & KEY_LEFT) ? -1 : 0;   /* the pad turns the board in the air; L and R stay L and R */
                  /* The spin starts at the measured rate (180 degrees in 20 air frames on the flat, 30 off a pipe) and
                   * builds while the pad is held, +0.5 a frame to a top of 20. A double-tap of the same direction is a
                   * quick 180 (Sk8land): six frames, no spin points. */
                  if (qtap_t) qtap_t--;
                  { int pdir = (kd & KEY_RIGHT) ? 1 : (kd & KEY_LEFT) ? -1 : 0;
                    if (pdir) { if (qtap_dir == pdir && qtap_t > 0) { q180_t = 6; q180_dir = pdir; qtap_t = 0; } else { qtap_dir = pdir; qtap_t = 12; } } }
                  if (q180_t) { yaw -= q180_dir * 30.0f; q180_t--; }
                  float base = (vert ? CF.spin_vert : 9.0f + SVST[4]) * CF.spin_speed;
                  if (sdir && spin_acc < base) spin_acc = base;
                  if (sdir) { spin_acc += CF.spin_build * CF.spin_speed; if (spin_acc > CF.spin_max * CF.spin_speed) spin_acc = CF.spin_max * CF.spin_speed; }
                  float rate = sdir ? spin_acc : 0.0f;
                  yaw -= sdir * rate;
                  spin += sdir * rate; }
                if (vy > 0.3f) vy = 0.3f;   /* no ramp may launch the skater out of the sky box: a cliff-edged ramp gave a huge rise rate */
                { float gr = CF.grav; if (vert) { gr = 0.0064f - SVST[3] * CF.hang; if (gr < 0.0042f) gr = 0.0042f; } vy -= gr; }   /* HANG TIME holds the vert air: 0.0064 now, 0.0049 at five points */
                sy += vy;
                /* the apex: the wall is below the skater again. No turn happens here - the mid-air turn used to swing the board
                 * round at the top and aim it back at the middle of the park, which is the bounce the owner saw. The board only
                 * turns round when it lands (land()). */
                if (vert && !vturn_done && vy <= 0) { vturn_done = 1; spd = spd < 0.07f ? 0.07f : spd; }
                if (vert && vturn_done && spd < 0.13f) spd += 0.0015f;
                if (vert) { float dy = yaw - yawvis; while (dy > 180) dy -= 360; while (dy < -180) dy += 360; yawvis += dy * 0.2f; } else yawvis = yaw;
                /* Air attitude: UP levels the board, DOWN pitches it. R levels the board once per air (Sk8land). */
                if ((kd & KEY_R) && !air_lv) { air_lv = 1; lv_t = 24; }
                if (lv_t) { lv_t--; for (int i = 0; i < 3; i++) { float near = (float)(int)((bt[i] >= 0 ? bt[i] + 180.0f : bt[i] - 180.0f) / 360.0f) * 360.0f; float step = 30.0f * CF.air_ctl; float dd = near - bt[i]; if (dd > step) bt[i] += step; else if (dd < -step) bt[i] -= step; else bt[i] = near; } }
                { int free_air = !(kh & (K_OLLIE | K_FLIP | K_GRAB));
                  int att_in = (free_air && (kh & KEY_UP)) ? -1 : (free_air && (kh & KEY_DOWN)) ? 1 : 0;
                  air_att += ((float)att_in - air_att) * 0.18f;
                  if (att_in < 0) { float step = 8.0f * CF.air_ctl; for (int i = 0; i < 3; i++) { float dd = bt[i] - bc[i]; if (dd > step) bc[i] += step; else if (dd < -step) bc[i] -= step; } } }
                /* Spine and hip transfer: R in the air over a spine or in a vert pipe. */
                if ((kd & KEY_R) && !xfer_done) { if (xfer_spine) { xfer_done = 1; yaw += 180.0f; yawvis = yaw; vy += 0.04f; } else if (vert) { xfer_done = 1; xfer_hip = 1; } }
                /* A held Y counts for the first flip of the air, so Y pressed at the lip is not lost to a timing gate.
                 * Further flips (double, triple) need a fresh press inside the window. */
                if ((kd & K_FLIP) || ((kh & K_FLIP) && flip_n == 0 && air_t > 1)) {
                    if ((kh & K_GRAB) && special >= 100) { add_trick(vert ? "SATELLITE AIR" : "JABRONI DRIVER", vert ? 1100 : 1000); special = 0; special_on = 40; bt[2] += 720; bt[1] += 360; }
                    else if (special >= 100 && seq_t && seq_b == 1 && seq_a == 2) { special = 0; special_on = 40; bt[2] += 720; grab = 1; grab_t = 0; add_trick("DOUBLE KICKFLIP INDY", 1200); }   /* UP, DOWN + Y */
                    else if (flip_n == 0 || air_t > flip_t + 4) {            /* the pads direction picks the flip; Y again inside the window doubles it */
                        /* the move book picks the base flip: 16 flips, each with its own board rotation and pose. A second
                         * and third Y inside the chain keep that base flip and only add the DOUBLE / TRIPLE word. */
                        const Trick *ft = flip_trick(dirx, diry, kh);
                        char nm2[48];
                        if (flip_n > 0 && flip_n < 3 && air_t - flip_t < 24) {
                            flip_n++;
                            const Trick *dbl = double_flip(ft);
                            snprintf(nm2, sizeof nm2, "%s %s", flip_n == 2 ? "DOUBLE" : "TRIPLE", ft->name);
                            int p = (flip_n == 2 && dbl) ? dbl->pts : ft->pts * flip_n;
                            add_trick(nm2, p); snprintf(air_last, sizeof air_last, "%s", nm2);
                        }
                        else { flip_n = 1; add_trick(ft->name, ft->pts); snprintf(air_last, sizeof air_last, "%s", ft->name); }
                        flip_t = air_t; flip_kind = ft->pose;
                        if (ft->axis == 1) bt[2] += ft->deg;
                        else if (ft->axis == 2) bt[1] += ft->deg;
                        else if (ft->axis == 3) { bt[2] += ft->deg; bt[1] += ft->deg / 2; }
                        else if (ft->axis == 4) bt[0] += ft->deg;
                        if (over_dump && !did_dumpster) { did_dumpster = 1; add_trick("GAP BONUS", 500); }
                    }
                }
                /* A grab starts on a HELD A, the way THPS plays: hold A and ollie and the grab is there in the air.
                 * A fresh press only used to work, so a held A gave no grab, and A alone in a vert air was swapped
                 * for METHOD. A alone is INDY now, and the pad picks the rest. */
                if (!grab && (kh & K_GRAB)) {
                    if (special >= 100 && seq_t && seq_b == 4 && seq_a == 2) { special = 0; special_on = 40; bt[1] += 900; add_trick("THE 900", 1500); }   /* RIGHT, DOWN + A */
                    else if (special >= 100 && seq_t && seq_b == 2 && seq_a == 1) { special = 0; special_on = 40; bt[2] += 720; bt[0] += 360; grab = 1; grab_t = 0; add_trick("SOPRANO AIR", 1300); snprintf(air_last, sizeof air_last, "SOPRANO AIR"); }   /* DOWN, UP + A */
                    else if (grab_n && air_t - grab_n < 24) {                 /* a second A press in the same air: the last two grab rows */
                        int code = (kh & KEY_DOWN) ? 28 : 27;
                        const Trick *gt = trick_nth(TT_GRAB, code);
                        if (gt) { grab = code + 1; grab_t = 0; grab_n = 0; add_trick(gt->name, gt->pts); snprintf(air_last, sizeof air_last, "%s", gt->name); }
                    } else {
                        int code = grab_code(dirx, diry, kh);           /* direction x L/R picks the row, as the move book prints it */
                        const Trick *gt = trick_nth(TT_GRAB, code);
                        if (gt) { grab = code + 1; grab_t = 0; grab_n = air_t ? air_t : 1; add_trick(gt->name, gt->pts); snprintf(air_last, sizeof air_last, "%s", gt->name); }
                    }
                }
                /* Body flips: a fresh B with UP or DOWN turns the whole body over; the second one in the same air is a double. */
                if ((kd & K_OLLIE) && !bflip_t) {
                    int up = (kd & KEY_UP) || (kh & KEY_UP), dn2 = (kd & KEY_DOWN) || (kh & KEY_DOWN);
                    if (up || dn2) {
                        int row = up ? (bflip_n ? 12 : 10) : (bflip_n ? 13 : 11);
                        const Trick *mt = trick_nth(TT_MISC, row);
                        if (mt) { add_trick(mt->name, mt->pts); bflip_n++; bflip_dir = up ? -1 : 1; bflip_t = 24; }
                    }
                }
                if (bflip_t) bflip_t--;
                if (grab) { grab_t++; if (kh & K_GRAB) combo_pts += 3; else grab = 0; }
                if (special_on) special_on--;
                if (still_t) still_t--;                                 /* let go of the coping after a drop-in, or holding X sticks you to it */
                if ((kh & K_GRIND) && try_grind(kh, dirx, 1)) {}   /* a held X takes a rail, a ledge or the coping on the way down */
                if (grind < 0 && !still_t) cope_catch(kh);
                float gx, gz; float gy = surf(sx, sz, &gx, &gz);
                { int g = in_gap(sx, sz); if (g) gap_in = g - 1; }
                if (grind < 0 && sy <= gy && vy < 0) {          /* the frame the board reaches the surface: a rail under it
                                                                 * takes the landing first, otherwise it is a landing */
                    if (!((kh & K_GRIND) && try_grind(kh, dirx, 1))) { sy = gy; land(); }
                }
            }
            if (grind < 0 && !bail_t) {
                float fx = sinf(yaw / DEG), fz = cosf(yaw / DEG);
                if (air) { fx = sinf((yaw + spin) / DEG); fz = cosf((yaw + spin) / DEG); }
                float nx = sx + fx * spd, nz = sz + fz * spd;
                if (air && vert) {                                  /* straight up off the lip; falling, the curve of the wall draws the board back in */
                    nx = sx + fx * spd * 0.22f; nz = sz + vz_air;
                    if (vy < 0) {
                        float sg = sz < 0 ? -1.0f : 1.0f;
                        vz_air -= sg * 0.0010f;
                        /* The falling board stays on the transition: past the base it would drop onto the flat, and past the
                         * coping onto the deck. Either landing turns the board in the wrong place and reads as a bounce out
                         * of the ramp. The ICW vert air already catches the board like this. */
                        if (fabsf(nz) < AZ - 4.0f) { nz = sg * (AZ - 4.0f); vz_air = 0; }
                        else if (fabsf(nz) > AZ - 2.25f) { nz = sg * (AZ - 2.25f); vz_air = 0; }
                    }
                }
                over_dump = 0; for (int oi = 0; oi < PK->nobs; oi++) { const Obst *o = &PK->obs[oi]; if (nx > o->x0 - 0.2f && nx < o->x1 + 0.2f && nz > o->z0 - 0.2f && nz < o->z1 + 0.2f && air && sy > o->h - 0.2f) over_dump = oi + 1; }
                int hit = solid_at(nx, nz, sy, 0.25f);
                if (hit) {                                                                      /* never stop dead against a wall or block: slide along it, then get pushed clear */
                    if (!solid_at(nx, sz, sy, 0.25f)) { nz = sz; spd *= 0.9f; }
                    else if (!solid_at(sx, nz, sy, 0.25f)) { nx = sx; spd *= 0.9f; }
                    else {
                        nx = sx; nz = sz; spd *= 0.35f; if (!air && spd > 0.05f) sfx_noise(500, 70);   /* a bonk, not a bail (Tony Hawk) */
                        if (dirx) { yaw += dirx > 0 ? 7 : -7; yawvis = yaw; }   /* only turn when the player steers: with no input this turned the board by itself */
                    }
                }
                if (hit && fabsf(nx - sx) + fabsf(nz - sz) < 0.5f * spd) { if (dirx) { yaw += dirx > 0 ? 6 : -6; yawvis = yaw; } spd *= 0.85f; }   /* head-on: turn away instead of pushing against it */
                { float cx, cz; int h2 = solid_at(nx, nz, sy, 0.25f);
                  for (int k = 0; h2 && k < 24; k++) { solid_centre(h2, &cx, &cz); float ex = nx - cx, ez = nz - cz, l = sqrtf(ex * ex + ez * ez); if (l < 0.01f) { ex = 1; ez = 0; l = 1; } nx += ex / l * 0.12f; nz += ez / l * 0.12f; h2 = solid_at(nx, nz, sy, 0.25f); } }
                if (nx < -(AX - 1.15f) || nx > AX - 1.15f) {
                    if (air && !vert && sy > 0.35f && spd > 0.04f && wr_t == 0 && (kh & KEY_X)) { wr_t = 30; wr_side = nx > 0 ? 1 : -1; wr_box = 0; wr_yaw = cosf(yaw / DEG) >= 0 ? 0.0f : 180.0f; nx = sx; add_misc(9); natas_done = 0; }
                    else if (air && !vert && sy > 0.25f && (kd & K_GRAB)) { yaw = cosf(yaw / DEG) >= 0 ? 0.0f : 180.0f; nx = sx; vy = 0.10f; spd *= 0.92f; yawvis = yaw; add_misc(17); }   /* A at the wall: FOOTPLANT */
                    else if (air && !vert && sy > 0.35f && (kd & K_OLLIE)) { yaw = cosf(yaw / DEG) >= 0 ? 0.0f : 180.0f; nx = sx; vy = 0.13f; spd *= 0.9f; yawvis = yaw; add_misc(8); }   /* the plant keeps the board on the wall's line, it no longer mirrors it back at the middle */
                    /* The side wall used to mirror the heading (yaw = -yaw), so touching it turned the board round 180
                     * degrees in one frame and rolled him back at the middle of the level at 60% speed - the owner's
                     * "bounce you towards the center of the level". A wall stops the board and lets it slide along the
                     * wall; the heading stays until the player steers. */
                    else { nx = nx < 0 ? -(AX - 1.15f) : AX - 1.15f; spd *= 0.84f; }
                }
                /* A wall stops the board; it must not turn the skater round in mid-air. Reversing the heading there is
                 * what fired a trick started on the way to a ramp back towards the middle of the level. In the air the
                 * board just stops at the wall and comes down where it is. */
                /* WP-7.163: the far end wall, in the levels that have one (the building facades of levels 0-3, the
                 * cinema and the leather club end walls, the built-in parks): hold X in the air beside it to wall
                 * ride along it on its line, the same way as the side walls. */
                int farwall = !is_new || is_cinema || is_leather;
                if (PK->qh <= 0 && fabsf(nz) >= AZ - 2.2f) {
                    if (farwall && air && !vert && sy > 0.35f && spd > 0.04f && wr_t == 0 && (kh & KEY_X)) { wr_t = 30; wr_side = 0; wr_box = 0; wr_yaw = sinf(yaw / DEG) >= 0 ? 90.0f : -90.0f; nz = sz; add_misc(9); natas_done = 0; }
                    else { nz = nz < 0 ? -(AZ - 2.2f) : AZ - 2.2f; spd *= 0.8f; }   /* stop at the wall, keep the heading: the ground mirror here was the same bounce */
                }
                if (PK->qh > 0) {   // the lip: roll up and over it to launch, roll along the deck behind it, or drop back in
                    float az = fabsf(nz), sg = nz < 0 ? -1.0f : 1.0f;
                    if (az >= AZ - 1.3f) {   /* the deck edge slows you a little, it used to stop you dead; holding X in the air here rides the building facade */
                        if (farwall && air && !vert && sy > 0.35f && spd > 0.04f && wr_t == 0 && (kh & KEY_X)) { wr_t = 30; wr_side = 0; wr_box = 0; wr_yaw = sinf(yaw / DEG) >= 0 ? 90.0f : -90.0f; nz = sz; add_misc(9); natas_done = 0; }
                        else { nz = sg * (AZ - 1.3f); if (!air) spd *= 0.9f; }
                    }
                    if (!air && fabsf(sz) >= AZ - 2.2f && az < AZ - 2.2f && spd > 0.05f) {   /* off the deck and into the ramp: drop in down the wall */
                        air = 1; air_t = 0; vert = 1; vturn_done = 1; sy = PK->qh; vy = 0; spin = 0; yaw = sz > 0 ? 180.0f : 0.0f; yawvis = yaw; nz = sg * (AZ - 2.25f); vz_air = -sg * 0.02f; board_reset();
                    } else if (!air && fabsf(sz) < AZ - 2.2f && az >= AZ - 2.2f && spd > 0.05f) {   /* with a run-up you launch off the lip; at walking pace you just roll onto the deck */
                        /* sy is not lifted to the lip: the board leaves from the height it is already at, so an ollie
                         * onto the bottom of the ramp does not pop a metre up in one frame. */
                        air = 1; air_t = 0; vert = 1; vturn_done = 0; spin = 0; yawvis = yaw; nz = sg * (AZ - 2.22f); board_reset();
                        /* The board's own speed becomes the rise. The old launch multiplied the run-up by 1.35 and capped it at
                         * 0.30, so a plain run-up threw the skater several metres up a two metre ramp. Now a plain run-up gives
                         * about 0.6 m of air over the coping and a pumped one about 1.6 m. The board leaves from where it is; it
                         * is not lifted to the deck. */
                        /* THPS quarter pipe: the height comes from the speed still on the board at the coping, not from a fixed pop.
                         * Measured on the old line: a 0.10 run-up arrived at 0.098 and gave the same 0.11 m of air as 0.16 and 0.22,
                         * because a constant 0.050 dominated the launch. Now 0.80 of the coping speed: a 0.15 run-up gives about
                         * 1.1 m over the coping and 37 air frames, a 0.06 crawl gives 3 cm, and B let go at the lip pays the ollie pop. */
                        vy = spd * CF.lip_launch + ((ku & K_OLLIE) ? CF.pop * 0.55f : 0.0f) + SVST[2] * 0.006f; if (vy > 0.19f + SVST[2] * 0.008f) vy = 0.19f + SVST[2] * 0.008f;
                        crouch_t = 0; xfer_spine = xfer_done = 0; air_att = 0; air_lv = lv_t = q180_t = qtap_dir = qtap_t = 0;
                        if (sy < PK->qh) sy = PK->qh;   /* the board leaves at the coping: measured before this line, the air began at
                                                         * 1.55 on a 2.2 pipe, so the arc spent its whole rise inside the wall */
                        vz_air = sg * 0.0015f; spd *= 0.95f;   /* the wall is vertical at the lip: the board goes almost straight up */
                        if (kh & KEY_X) cope_catch(kh);                          // hold X: catch the coping on the way down, not on the launch frame
                    } else if (air && !vert && az >= AZ - 2.2f && sy < PK->qh - 0.2f) { nz = sg * (AZ - 2.25f); spd *= 0.7f; }   // flew into the wall below the lip: stop at it, do not turn him back towards the middle
                }
                /* WP-7.163: a wall ride on a solid face (shop fronts, food court walls, dumpsters). The face is held
                 * WALL_GAP in front of it; the ride ends when the face runs out at a corner or below the skater. */
                if (wr_t > 0 && wr_box) {
                    if (solid_at(nx - wr_nx * (WALL_GAP + 0.07f), nz - wr_nz * (WALL_GAP + 0.07f), sy, 0.0f) != wr_hit || solid_at(nx + wr_tx * (WALL_GAP + 0.05f), nz + wr_tz * (WALL_GAP + 0.05f), sy, 0.25f)) wr_t = 0;
                } else if (wr_t == 0 && air && !vert && sy > 0.35f && (spd > 0.04f || hit) && (kh & KEY_X) && wr_face(nx, nz, sy)) {
                    float dd = nx * wr_nx + nz * wr_nz - wr_c;
                    nx += wr_nx * (WALL_GAP - dd); nz += wr_nz * (WALL_GAP - dd);
                    wr_t = 30; wr_box = 1; yaw = wr_yaw; yawvis = yaw; spin = 0; add_misc(9); natas_done = 0;
                }
                sx = nx; sz = nz;
                if (is_prison && (fabsf(sx) >= AX - 1.25f || fabsf(sz) >= AZ - 2.3f)) { bail(); say("SNIPER! NO ESCAPE!"); if (sx > AX - 1.25f) sx = AX - 2.0f; if (sx < -(AX - 1.25f)) sx = -(AX - 2.0f); if (sz > AZ - 2.3f) sz = AZ - 3.0f; if (sz < -(AZ - 2.3f)) sz = -(AZ - 3.0f); }
                if (!air && !bail_t && grind < 0 && in_pit(sx, sz)) { bail(); say("FELL IN THE GAP!"); }
                if (sx < -(AX - 1.2f)) sx = -(AX - 1.2f); if (sx > AX - 1.2f) sx = AX - 1.2f;
                if (sz < -(AZ - 1.2f)) sz = -(AZ - 1.2f); if (sz > AZ - 1.2f) sz = AZ - 1.2f;   /* follow the arena, not the old 32 m slab: a campaign level is 68 m deep and its quarter pipes sit at AZ - 2.2 m, so a fixed +-15 m clamp made them unreachable */
                if (vert && !air) vert = 0;
                if (air && vert && sy > 0 && fabsf(sz) < (PK->qh > 0 ? AZ - 4.2f : 12.0f)) vert = 0;
            }
        }
        for (int i = 0; i < 7; i++) if (!((letters >> i) & 1)) {
            float dx = LET[i][0] - sx, dy = LET[i][1] - (sy + 0.9f), dz = LET[i][2] - sz;
            if (dx * dx + dy * dy + dz * dz < 2.4f) { letters |= 1 << i; score += 250; if (letters == 127) { score += 5000; say("ALL LETTERS!"); } }
        }
        gb_collect(); cb_collect();
        if (grind >= 0) { g_last = grind; g_left = 24; } else if (g_left) g_left--;
        if (CAMP_N && CAMP_I == 2) walkers_tick();
        if (is_mall) { shoppers_tick(); guards_tick(); }
        if (is_cinema) patrons_tick();
        if (grind >= 0) { gframes++; if (gframes > best_grind) best_grind = gframes; if (++endless_t == 180) add_misc(21); } else { gframes = 0; endless_t = 0; }   /* ENDLESS: three seconds on a rail */
        if (manual) { mframes++; if (mframes > best_manual) best_manual = mframes; } else mframes = 0;
        for (int gi = 0; gi < 3 && !free_mode; gi++) if (!goal_done[gi] && goal_ok(gi)) { goal_done[gi] = 1; score += 1000; say("GOAL DONE! +1000"); sfx_blip(660, 100); sfx_blip(990, 100); sfx_blip(1320, 100); }
        skate_draw();
        swiWaitForVBlank();
        g_polys = GFX_POLYGON_RAM_USAGE; g_verts = GFX_VERTEX_RAM_USAGE;   /* last frame's polygon / vertex use (limits 2048 / 6144): kept for the test probe */
        if ((frame % 6) == 0) skate_hud();
    }
    bank();
    int pts0 = sv_pts(), newrec = 0, li = CAMP_N ? CAMP_I : 0; if (li >= SV_LV) li = SV_LV - 1;
    int open0 = levels_open(), unl0 = sk_unlocked();
    if (!free_mode) sv_commit_run(&newrec);
    int open1 = levels_open(), unl1 = sk_unlocked();
    int gained = sv_pts() - pts0;      /* all seven letters and every slice of gabagool on this level */
    // results
    fill_rect(fb, 0, 24, 256, 192, RGB15(2, 2, 5));
    fill_rect(fb, 0, 24, 256, 26, RGB15(8, 28, 12));
    char b[64]; int done = goal_done[0] + goal_done[1] + goal_done[2];
    draw_text_c(fb, font_big_bin, 128, 36, "RUN OVER", RGB15(31, 31, 31));
    sprintf(b, "FINAL SCORE  %d", score); draw_text_c(fb, font_big_bin, 128, 52, b, RGB15(31, 27, 8));
    if (free_mode) strcpy(b, "FREE SKATE - NOTHING SAVED"); else if (newrec) strcpy(b, "NEW RECORD!"); else sprintf(b, "BEST  %d", SV.hi[li]);
    draw_text_c(fb, font_ui_bin, 128, 66, b, newrec ? RGB15(31, 27, 8) : RGB15(20, 21, 27));
    sprintf(b, "GOALS DONE  %d / 3", done); draw_text_c(fb, font_ui_bin, 128, 78, b, done == 3 ? RGB15(10, 31, 12) : RGB15(24, 28, 31));
    for (int i = 0; i < 3; i++) { sprintf(b, "%s %s", goal_done[i] ? "[X]" : "[ ]", PK->goal[i].type == 0 ? "SCORE GOAL" : PK->goal[i].text); fitw(b, 220, font_ui_bin); draw_text_c(fb, font_ui_bin, 128, 89 + i * 10, b, goal_done[i] ? RGB15(10, 31, 12) : RGB15(22, 22, 28)); }
    sprintf(b, "BEST COMBO %d  MAX SPIN %d", best_combo, best_spin * 180); draw_text_c(fb, font_ui_bin, 128, 122, b, RGB15(24, 28, 31));
    sprintf(b, "GRIND %d  MANUAL %d  CASH %d/%d", best_grind, best_manual, cb_count, cb_n); draw_text_c(fb, font_ui_bin, 128, 132, b, RGB15(24, 28, 31));
    if (CAMP_N > 1) { int nf = 0; for (int i = 0; i < 9; i++) nf += (lv_full >> i) & 1; sprintf(b, "LEVEL %d / %d  CLEAN %d/9  GABAGOOL %d/9", CAMP_I + 1, CAMP_N, nf, sv_bits(gb_full & 511)); draw_text_c(fb, font_ui_bin, 128, 143, b, RGB15(20, 21, 27)); }
    draw_text_c(fb, font_ui_bin, 128, 153, CAMP_N > 1 ? (ending_due() ? "PRESS A: SEE THE ENDING" : CAMP_I + 1 < levels_open() ? "PRESS A: NEXT LEVEL" : "PRESS A: BACK TO LEVEL 1") : "PRESS A", RGB15(20, 21, 27));
    if (gained > 0) { sprintf(b, "+%d STAT POINT%s  (STATS MENU)", gained, gained > 1 ? "S" : ""); draw_text_c(fb, font_ui_bin, 128, 163, b, RGB15(10, 31, 12)); }
    if (open1 > open0 || unl1 > unl0) {
        if (unl1 > unl0) strcpy(b, "ADRIANA AND FEECH UNLOCKED!");
        else sprintf(b, "NEW LEVEL: %s!", level_name(open1 - 1));                     /* WP-7.155: name the level that just opened */
        fitw(b, 246, font_ui_bin);
        draw_text_c(fb, font_ui_bin, 128, 174, b, RGB15(31, 27, 8));
    } else if (!free_mode && CAMP_I < 5 && skater_sel >= 1 && skater_sel <= 4) {
        if (sk_has5(skater_sel)) sprintf(b, "%s 5/5 - %s OPEN!", SKN[skater_sel], SK_OPENS[skater_sel]);
        else sprintf(b, "%s %d/5 - 5/5 OPENS %s", SKN[skater_sel], sk_n5(skater_sel), SK_OPENS[skater_sel]);
        fitw(b, 246, font_ui_bin);
        draw_text_c(fb, font_ui_bin, 128, 174, b, sk_has5(skater_sel) ? RGB15(10, 31, 12) : RGB15(24, 28, 31));
    }
    for (int i = 0; i < 30; i++) { skate_draw(); swiWaitForVBlank(); }
    sfx_stop_loop();
    int quit = 0;
    while (1) { input_scan(); u32 kd = keys_down(); if (kd & (KEY_A | KEY_START | KEY_TOUCH)) { quit = (kd & KEY_START) != 0; break; } frame++; skate_draw(); swiWaitForVBlank(); }
    return quit;
}

/* ---------------------------------------------------------------- title screen + menu
 * The game opened straight into a level before this. It now boots to the show's title card: the city at dusk,
 * the logo, and a menu (start, pick a level, credits) on the top screen, with the controls spelled out at the
 * bottom. UP / DOWN choose, LEFT / RIGHT pick the level, A selects, START skates. */
static int menu_sel;
static const char *level_name(int i)
{
    if (!CAMP_N) return "QUARRY PLAZA";
    if (i < 0 || i >= CAMP_N) i = 0;
    return CAMP[i][0] ? (const char *)CAMP[i] : "GLORIFIED CREW";
}
/* menu backdrop: waterfront skyline at dusk, a suspension bridge, lit water, and the Bada Bing sign + doorway */
#include "title_logo.h"
static void title_bg(void)
{
    for (int y = 0; y < 124; y++) {                                             /* dusk sky, violet -> orange at the horizon */
        int r = 4 + y / 8, g = 2 + y / 14, b = 14 + y / 12;
        if (y > 70) { r += (y - 70) / 3; g += (y - 70) / 6; b -= (y - 70) / 8; }
        if (r > 31) r = 31; if (g > 31) g = 31; if (b < 0) b = 0; if (b > 31) b = 31;
        fill_rect(fb, 0, y, 256, y + 1, RGB15(r, g, b));
    }
    for (int i = 0; i < 28; i++) { int x = (i * 71) % 250 + 3, y = (i * 37) % 60 + 2; fill_rect(fb, x, y, x + 1, y + 1, RGB15(24, 24, 20)); }
    for (int i = 0; i < 14; i++) {                                              /* far skyline, hazy */
        int x = i * 20 - 4, h = 14 + ((i * 53) % 5) * 6;
        fill_rect(fb, x, 124 - h, x + 16, 124, RGB15(9, 7, 14));
    }
    /* bridge: two towers, deck, sagging cables, hangers */
    fill_rect(fb, 70, 120, 200, 122, RGB15(4, 4, 8));
    for (int t = 0; t < 2; t++) {
        int tx = t ? 168 : 100;
        fill_rect(fb, tx, 84, tx + 3, 124, RGB15(4, 4, 8)); fill_rect(fb, tx - 1, 84, tx + 4, 86, RGB15(4, 4, 8));
        fill_rect(fb, tx, 100, tx + 3, 102, RGB15(8, 6, 12));
    }
    for (int x = 70; x < 200; x++) {
        int d = (x - 134) * (x - 134) / 90, y;
        y = 112 + (d > 28 ? 28 : d) - 12 + 2; if (x > 101 && x < 169) y = 86 + ((x - 134) * (x - 134)) / 90 * 1;
        if (y > 120) y = 120; if (y < 86) y = 86;
        fill_rect(fb, x, y, x + 1, y + 1, RGB15(6, 5, 10));
        if (x % 7 == 0 && y < 119) fill_rect(fb, x, y, x + 1, 120, RGB15(6, 5, 10));
        if (x % 5 == 0) fill_rect(fb, x, 118, x + 1, 119, RGB15(30, 24, 8));
    }
    for (int i = 0; i < 11; i++) {                                              /* near towers with lit windows; one stepped tower on the left */
        int x = i * 25 - 6, h = 18 + ((i * 37) % 6) * 8, w = 18 + (i % 3) * 5;
        if (x > 190) continue;
        if (i == 1) { x = 26; w = 18; h = 70; }
        fill_rect(fb, x, 130 - h, x + w, 130, RGB15(5, 5, 10));
        if (i == 1) { fill_rect(fb, x + 4, 130 - h - 14, x + w - 4, 130 - h, RGB15(5, 5, 10)); fill_rect(fb, x + 7, 130 - h - 24, x + w - 7, 130 - h - 14, RGB15(5, 5, 10)); fill_rect(fb, x + w / 2, 130 - h - 34, x + w / 2 + 1, 130 - h - 24, RGB15(5, 5, 10)); }
        for (int wy = 130 - h + 4; wy < 126; wy += 6) for (int wx = x + 3; wx < x + w - 3; wx += 5) if (((wx + wy * 3 + i) % 3) != 0) fill_rect(fb, wx, wy, wx + 2, wy + 3, RGB15(30, 22, 7));
    }
    fill_rect(fb, 0, 124, 256, 130, RGB15(5, 5, 9));                           /* shore */
    for (int x = 2; x < 200; x += 6) fill_rect(fb, x, 126, x + 1, 127, RGB15(30, 22, 8));
    for (int y = 130; y < 192; y++) {                                           /* water */
        int k = (y - 130) / 8;
        fill_rect(fb, 0, y, 256, y + 1, RGB15(3 + k / 2, 3 + k / 2, 12 - k / 2 > 5 ? 12 - k / 2 : 5));
    }
    for (int i = 0; i < 46; i++) {                                              /* window light shimmering in the water */
        int x = (i * 41) % 200, len = 14 + (i * 7) % 26, sh = (((frame >> 3) + i) % 4) - 1;
        for (int y = 132 + (i % 3); y < 132 + len; y += 3) {
            int xx = x + sh * ((y >> 2) & 1);
            fill_rect(fb, xx, y, xx + 2 + (i % 2), y + 1, (i % 3) ? RGB15(22, 16, 7) : RGB15(14, 10, 24));
        }
    }
    {   /* Bada Bing: brick wall, neon sign, red doorway, rope line */
        int fl = ((frame >> 4) % 11) == 0;
        fill_rect(fb, 196, 54, 256, 150, RGB15(7, 3, 4));
        for (int y = 56; y < 150; y += 6) fill_rect(fb, 196, y, 256, y + 1, RGB15(4, 2, 3));
        fill_rect(fb, 200, 58, 254, 86, RGB15(3, 1, 4));
        fill_rect(fb, 200, 58, 254, 59, RGB15(31, 8, 18)); fill_rect(fb, 200, 85, 254, 86, RGB15(31, 8, 18));
        fill_rect(fb, 200, 58, 201, 86, RGB15(31, 8, 18)); fill_rect(fb, 253, 58, 254, 86, RGB15(31, 8, 18));
        draw_text(fb, font_ui_bin, 206, 62, "BADA", fl ? RGB15(14, 4, 9) : RGB15(31, 12, 22));
        draw_text(fb, font_ui_bin, 206, 73, "BING!", fl ? RGB15(14, 4, 9) : RGB15(31, 12, 22));
        fill_rect(fb, 244, 66, 247, 69, RGB15(31, 12, 22)); fill_rect(fb, 243, 69, 248, 78, RGB15(31, 12, 22)); fill_rect(fb, 245, 78, 250, 80, RGB15(31, 12, 22));
        fill_rect(fb, 202, 94, 254, 150, RGB15(21, 2, 5));                      /* red-lit doorway */
        fill_rect(fb, 202, 94, 254, 96, RGB15(3, 2, 3)); fill_rect(fb, 226, 94, 229, 150, RGB15(3, 2, 3));
        fill_rect(fb, 210, 112, 218, 150, RGB15(4, 1, 3)); fill_rect(fb, 211, 106, 217, 113, RGB15(4, 1, 3));    /* two silhouettes */
        fill_rect(fb, 236, 108, 244, 150, RGB15(4, 1, 3)); fill_rect(fb, 237, 102, 243, 109, RGB15(4, 1, 3));
    }
    for (int y = 150; y < 192; y++) {                                           /* sidewalk, angled edge into the water */
        int x0 = 190 - (y - 150) * 2; if (x0 < 60) x0 = 60;
        fill_rect(fb, x0, y, 256, y + 1, y < 158 ? RGB15(11, 8, 13) : RGB15(9, 7, 11));
    }
    for (int i = 0; i < 4; i++) { int px = 168 + i * 20, py = 156 + i * 8; fill_rect(fb, px, py - 10, px + 2, py, RGB15(24, 24, 28)); fill_rect(fb, px - 1, py - 12, px + 3, py - 10, RGB15(26, 20, 6)); }
}
static int title_phase;                      /* 0 = PRESS START over the sandwich scene, 1 = the menu, 2 = save-slot picker */
static const char *const SKN[7] = { "TONY", "JUNIOR", "PAULIE", "CHRIS", "VITO", "ADRIANA", "FEECH" };
static char slotMsg[48]; static int slotMsgT, eraseArm;
static void title_paint(void)
{
    u16 *real = fb; fb = ui_back;
    title_bg();
    for (int ly = 0; ly < TLOGO_H; ly++) for (int lx = 0; lx < TLOGO_W; lx++) { unsigned short c = TLOGO[ly * TLOGO_W + lx]; if (c) fb[(3 + ly) * 256 + 40 + lx] = c | 0x8000; }   /* the user's logo art */
    fill_rect(fb, 70, 74, 186, 86, RGB15(2, 1, 5));
    draw_text_c(fb, font_ui_bin, 128, 76, "GLORIFIED CREW", RGB15(238 >> 3, 100 >> 3, 40 >> 3));
    if (!title_phase) {
        if ((frame >> 5) & 1) draw_text_c(fb, font_big_bin, 128, 100, "PRESS START", RGB15(31, 31, 31));
        draw_text_c(fb, font_ui_bin, 128, 178, "NOTAREAL GAME STUDIO  2026", RGB15(22, 20, 26));
        fb = real; ui_flip(fb); return;
    }
    if (title_phase == 2) {
        const u16 gold = RGB15(28, 22, 8), wh = RGB15(28, 28, 30), gr = RGB15(16, 17, 19), grn = RGB15(12, 26, 12);
        char b[64];
        fill_rect(fb, 0, 0, 256, 192, RGB15(2, 3, 6));
        draw_text_c(fb, font_ui_bin, 128, 14, "NOTAREAL GAME STUDIO", gr);
        draw_text_c(fb, font_big_bin, 128, 30, "TONY SOPRANO", gold);
        draw_text_c(fb, font_ui_bin, 128, 50, "PRO SKATER - GLORIFIED CREW", wh);
        draw_text_c(fb, font_ui_bin, 128, 68, "SELECT A SAVE SLOT", wh);
        for (int i = 0; i < SV_SLOTS; i++) {
            int y = 86 + i * 28, sel = (i == menuSlot);
            fill_rect(fb, 16, y, 240, y + 24, sel ? RGB15(12, 13, 9) : RGB15(5, 7, 6));
            u16 ed = sel ? gold : gr;
            fill_rect(fb, 16, y, 240, y + 1, ed); fill_rect(fb, 16, y + 23, 240, y + 24, ed);
            fill_rect(fb, 16, y, 17, y + 24, ed); fill_rect(fb, 239, y, 240, y + 24, ed);
            if (!slotInfo[i].valid) {
                sprintf(b, "SLOT %d   NEW GAME", i + 1); draw_text(fb, font_ui_bin, 22, y + 3, b, sel ? gold : wh);
                draw_text(fb, font_ui_bin, 22, y + 13, "EMPTY SLOT", gr);
            } else {
                sprintf(b, "SLOT %d   %s   %d%%", i + 1, SKN[slotInfo[i].skater], slotInfo[i].pct);
                draw_text(fb, font_ui_bin, 22, y + 3, b, sel ? gold : wh);
                sprintf(b, "GOALS %d/%d  CLEAN %d/9%s", slotInfo[i].goals, SV_LV * 3, slotInfo[i].clean, slotInfo[i].ending ? "  ENDING" : "");
                draw_text(fb, font_ui_bin, 22, y + 13, b, grn);
            }
        }
        if (slotMsgT > 0) draw_text_c(fb, font_ui_bin, 128, 174, slotMsg, gold);
        else draw_text_c(fb, font_ui_bin, 128, 174, slotInfo[menuSlot].valid ? "A LOAD  X ERASE  UP/DOWN PICK" : "A START NEW GAME  UP/DOWN PICK", gr);
        draw_text_c(fb, font_ui_bin, 128, 184, "B BACK", gr);
        fb = real; ui_flip(fb); return;
    }
    fill_rect(fb, 30, 88, 226, 160, RGB15(4, 4, 7));                         /* menu panel: text stays readable over the city */
    fill_rect(fb, 30, 88, 226, 89, RGB15(20, 16, 6));
    {   /* menu */
        char b[64];
        for (int i = 0; i < 6; i++) {
            int y = 91 + i * 11;
            if (i == 2 && !CAMP_N) continue;
            if (i == menu_sel) { fill_rect(fb, 40, y - 2, 216, y + 9, RGB15(20, 14, 26)); fill_rect(fb, 40, y - 2, 43, y + 9, RGB15(31, 26, 4)); }
            if (i == 0) strcpy(b, "START GAME");
            else if (i == 1) sprintf(b, "LEVEL %d: %s", CAMP_N ? CAMP_I + 1 : 1, level_name(CAMP_I));
            else if (i == 2) { if (sk_unlocked() > 1) sprintf(b, "SKATER: < %s >", SKN[skater_sel]); else strcpy(b, "SKATER: TONY  (LOCKED)"); }
            else if (i == 3) strcpy(b, "FREE SKATE");
            else if (i == 4) { int p = sv_pts(); if (p > 0) sprintf(b, "STATS  (%d POINT%s)", p, p > 1 ? "S" : ""); else strcpy(b, "STATS + RECORDS"); }
            else strcpy(b, "CREDITS");
            draw_text_c(fb, font_ui_bin, 128, y, b, i == menu_sel ? RGB15(31, 31, 31) : (i == 4 && sv_pts() > 0 ? RGB15(10, 31, 12) : RGB15(20, 20, 26)));
        }
        char h[64]; h[0] = 0;
        if (menu_sel == 1) { int li = CAMP_N ? CAMP_I : 0; if (li >= SV_LV) li = SV_LV - 1; sprintf(h, "< > LEVEL  BEST %u  GABAGOOL %d/9%s", (unsigned)SV.hi[li], sv_bits(gb_full & 511), (lv_full >> li) & 1 ? "  CLEAN" : ""); }
        else if (menu_sel == 2) {
            if (sk_unlocked() > 1) {
                if (skater_sel >= 1 && skater_sel <= 4) {   /* WP-7.155: show the 5-level unlock progress */
                    if (sk_has5(skater_sel)) sprintf(h, "%s 5/5 - %s OPEN!", SKN[skater_sel], SK_OPENS[skater_sel]);
                    else sprintf(h, "%s %d/5 - 5/5 OPENS %s", SKN[skater_sel], sk_n5(skater_sel), SK_OPENS[skater_sel]);
                } else strcpy(h, "< > PICK YOUR SKATER - 5 LEVELS OPENS");
            } else strcpy(h, "ALL GABAGOOL IN A LEVEL UNLOCKS ONE");
        }
        else if (menu_sel == 3) strcpy(h, "NO TIMER, NO SCORE KEPT");
        else if (menu_sel == 4) strcpy(h, "SPEND POINTS, SEE BEST RUNS");
        else strcpy(h, "UP/DOWN CHOOSE   A SELECT   START SKATE");
        fitw(h, 246, font_ui_bin);
        draw_text_c(fb, font_ui_bin, 128, 162, h, RGB15(24, 24, 20));
    }
    draw_text_c(fb, font_ui_bin, 128, 178, "NOTAREAL GAME STUDIO  2026", RGB15(22, 20, 26));
    fb = real; ui_flip(fb);
}
static void credits_paint(void)
{
    u16 *real = fb; fb = ui_back;
    fill_rect(fb, 0, 0, 256, 192, RGB15(2, 2, 4));
    draw_text_c(fb, font_big_bin, 128, 18, "GLORIFIED CREW", RGB15(31, 26, 4));
    static const char *L[] = {
        "TONY SOPRANO PRO SKATER", "FOUR NEIGHBOURHOODS, ONE BOARD",
        "NORTH CALDWELL - SATRIALE'S", "BADA BING - WASTE MANAGEMENT",
        "", "AN UNOFFICIAL FAN PARODY", "NOT AFFILIATED WITH HBO",
        "MADE WITH NOTAREAL GAME STUDIO", "MAKE YOUR OWN GAME:", "GITHUB.COM/NOTAREALGAMESTUDIO", "", "A / B / START: BACK" };
    for (int i = 0; i < (int)(sizeof L / sizeof L[0]); i++) draw_text_c(fb, font_ui_bin, 128, 44 + i * 12, L[i], i > 7 ? RGB15(16, 16, 22) : RGB15(24, 24, 28));
    fb = real; ui_flip(fb);
}
/* Eight stats, as the plan asks: one per balance meter, plus the real game's speed, ollie, air, hang time and spin.
 * The old four were SPEED, AIR, BALANCE (landings) and SPIN; st[0] and st[1] keep their meaning, so a migrated save
 * keeps the points it had. There is no SWITCH stat: this engine has no switch stance, and a stat that changes nothing
 * would be a lie on the menu. */
static const char *const ST_NAME[9] = { "SPEED", "OLLIE", "AIR", "HANG TIME", "SPIN", "RAIL BAL", "LIP BAL", "MANUAL BAL", "SWITCH" };
static const char *const ST_HELP[9] = { "TOP SPEED", "GROUND JUMP", "VERT AIR HEIGHT", "TIME IN A VERT AIR", "FASTER SPINS", "GRIND BALANCE", "LIP BALANCE", "MANUAL BALANCE", "SWITCH LANDINGS" };
static void stats_screen(void)
{
    int sel = 0;
    for (;;) {
        u16 *real = fb; fb = ui_back; char b[64];
        fill_rect(fb, 0, 0, 256, 192, RGB15(2, 2, 4));
        draw_text_c(fb, font_big_bin, 128, 6, "STATS", RGB15(31, 26, 4));
        sprintf(b, "POINTS TO SPEND: %d", sv_pts()); draw_text_c(fb, font_ui_bin, 128, 26, b, sv_pts() ? RGB15(10, 31, 12) : RGB15(20, 20, 26));
        for (int i = 0; i < 9; i++) {
            int y = 34 + i * 11;
            if (i == sel) fill_rect(fb, 14, y - 2, 242, y + 9, RGB15(20, 14, 26));
            sprintf(b, "%s", ST_NAME[i]); draw_text(fb, font_ui_bin, 20, y, b, RGB15(31, 31, 31));
            char bar[12]; for (int k = 0; k < 5; k++) bar[k] = k < SVST[i] ? '#' : '-'; bar[5] = 0;
            draw_text(fb, font_ui_bin, 92, y, bar, RGB15(31, 26, 4));
            draw_text(fb, font_ui_bin, 124, y, ST_HELP[i], RGB15(26, 26, 31));
        }
        draw_text_c(fb, font_ui_bin, 128, 138, "BEST RUNS", RGB15(31, 26, 4));
        { int ord[SV_LV], cnt = CAMP_N ? CAMP_N : 1; if (cnt > SV_LV) cnt = SV_LV;
          for (int i = 0; i < cnt; i++) ord[i] = i;
          for (int i = 0; i < cnt; i++) for (int j = i + 1; j < cnt; j++) if (SV.hi[ord[j]] > SV.hi[ord[i]]) { int tt = ord[i]; ord[i] = ord[j]; ord[j] = tt; }
          for (int i = 0; i < cnt && i < 5; i++) { int li = ord[i];   /* best five runs across all nine levels */
              sprintf(b, "%d %-14.14s %6u  %d/3 GOALS%s", li + 1, level_name(li), (unsigned)SV.hi[li], sv_bits(SV.goals[li] & 7), (lv_full >> li) & 1 ? " CLEAN" : "");
              draw_text(fb, font_ui_bin, 8, 148 + i * 7, b, RGB15(22, 22, 28)); } }
        draw_text_c(fb, font_ui_bin, 128, 184, sv_ok ? "A SPEND  B BACK  (SAVED)" : "A SPEND  B BACK  (NOT SAVED)", RGB15(16, 16, 22));
        fb = real; ui_flip(fb); swiWaitForVBlank(); input_scan(); u32 kd = keys_down();
        if (kd & KEY_UP) sel = (sel + 8) % 9;
        if (kd & KEY_DOWN) sel = (sel + 1) % 9;
        if ((kd & KEY_A) && sv_pts() > 0 && SVST[sel] < 5) { SVST[sel]++; sfx_blip(990, 40); sv_save(); }
        if (kd & (KEY_B | KEY_START)) break;
    }
}
static int boot_park;                       /* CAMP_I + 1 when the park for that level is already built (set by the boot cutscene) */
static void title_attract(int *shown)
{
    if (CAMP_I == *shown && !look_dirty) return;
    look_dirty = 0;
    if (boot_park == CAMP_I + 1) boot_park = 0;                 /* the boot cutscene just built this park: do not build it again (that was a 2.7 s freeze at the end of the intro) */
    else { boot_park = 0; load_park(); build_park(); set_sk_look(); }
    sx = PK->sx; sz = PK->sz; sy = 0; vy = 0; yaw = PK->yaw; yawvis = yaw; camyaw = yaw; cam_spd = 0; spd = 0; air = 0; grind = -1; grab = 0; bail_t = 0; manual = 0; crouch = 0; crouch_t = 0; sw = 0; air_att = 0; xfer_spine = xfer_hip = xfer_done = 0; pitch_s = roll_s = spin = 0;
    sk_m.init = 0; board_reset(); *shown = CAMP_I;
}

/* ---------------------------------------------------------------- boot cutscene
 * A scripted ride shown before the title menu, in North Caldwell: Tony carves at the lens and kickflips over
 * it, then drops into a long manual that the camera tracks three-quarter front. Every frame is scripted here -
 * position, pose, board flip, camera aim - so nothing touches the saved game state, and any button skips
 * straight to the menu. */
#define CS_POOL 112
#define CS_LEN (CS_POOL + 98)
static float cs_ease(float t) { t = t < 0 ? 0 : t > 1 ? 1 : t; return t * t * (3.0f - 2.0f * t); }
static float cs_lerp(float a, float b, float t) { return a + (b - a) * t; }
/* ================================================================ storyboard scenes
 * Three places from the show, each its own recorded display list (viewed from +z, x to the right):
 *   1 the Soprano pool: stone coping to grind, a house behind, ducks on the water
 *   2 the Bada Bing: swinging doors, a raised stage, two poles, the neon sign
 *   3 Satriale's: brick front, striped awning, SATRIALE'S sign, street and curb
 * The lettering is a 5x7 block font drawn as flat quads, so a sign costs a few dozen polygons, not hundreds. */
static void flat(float x0, float z0, float x1, float z1, float y, int r, int g, int b)           /* horizontal quad */
{ BIND(0); BEGIN(GL_QUADS); C(r, g, b); V(x0, y, z0); V(x1, y, z0); V(x1, y, z1); V(x0, y, z1); END(); }
static void zq(float x0, float y0, float x1, float y1, float z, int r, int g, int b)             /* wall facing +z */
{ BIND(0); BEGIN(GL_QUADS); C(r, g, b); V(x0, y0, z); V(x1, y0, z); V(x1, y1, z); V(x0, y1, z); END(); }
static void xq(float x, float y0, float z0, float y1, float z1, int r, int g, int b)             /* wall facing +x */
{ BIND(0); BEGIN(GL_QUADS); C(r, g, b); V(x, y0, z0); V(x, y0, z1); V(x, y1, z1); V(x, y1, z0); END(); }
static void sky_quads(void)
{
    if (!tSkyL) return;
    BIND(tSkyL); BEGIN(GL_QUADS);
    for (int k = 0; k < 4; k++) {
        float e = 28, ax = k == 0 ? -e : k == 1 ? e : k == 2 ? e : -e, az = k == 0 ? -e : k == 1 ? -e : k == 2 ? e : e, bx = k == 0 ? e : k == 1 ? e : k == 2 ? -e : -e, bz = k == 0 ? -e : k == 1 ? e : k == 2 ? e : -e;
        C(255, 255, 255); T(0, 64); V(ax, -1, az); T(128, 64); V(bx, -1, bz); T(128, 0); V(bx, 24, bz); T(0, 0); V(ax, 24, az);
    }
    END(); BIND(0);
}
static void tree(float x, float z, float s)
{
    box(x - 0.18f * s, 0, z - 0.18f * s, x + 0.18f * s, 2.4f * s, z + 0.18f * s, 96, 70, 46); prop(x - 0.3f * s, z - 0.3f * s, x + 0.3f * s, z + 0.3f * s, 2.4f * s);
    box(x - 1.2f * s, 2.2f * s, z - 1.2f * s, x + 1.2f * s, 3.6f * s, z + 1.2f * s, 52, 112, 58);
    box(x - 0.8f * s, 3.6f * s, z - 0.8f * s, x + 0.8f * s, 4.5f * s, z + 0.8f * s, 66, 130, 68);
}
static void win(float x0, float y0, float x1, float y1, float z, int lit)
{
    zq(x0 - 0.12f, y0 - 0.12f, x1 + 0.12f, y1 + 0.12f, z + 0.01f, 236, 232, 220);
    zq(x0, y0, x1, y1, z + 0.03f, lit ? 250 : 120, lit ? 226 : 150, lit ? 150 : 176);
    zq(x0 + (x1 - x0) * 0.48f, y0, x0 + (x1 - x0) * 0.52f, y1, z + 0.05f, 236, 232, 220);
}
static void geo_pool(void)
{
    sky_quads();
    flat(-29, -29, 29, -10, -0.03f, 74, 124, 62); flat(-29, -10, -16, 29, -0.03f, 74, 124, 62);     /* lawn around the deck (every coordinate stays inside +/-32 m: the DS vertex format wraps past that) */
    flat(16, -10, 29, 29, -0.03f, 74, 124, 62); flat(-16, 9.5f, 16, 29, -0.03f, 74, 124, 62);
    flat(-16, -10, 16, 0, 0, 196, 190, 178); flat(-16, 0, -8, 9.5f, 0, 196, 190, 178); flat(8, 0, 16, 9.5f, 0, 196, 190, 178); flat(-8, 7, 8, 9.5f, 0, 196, 190, 178);
    flat(-8, 0, 8, 7, -0.55f, 46, 138, 204);                                         /* the water */
    for (int i = 0; i < 5; i++) flat(-7.4f + i * 3.2f, 1.2f + (i & 1) * 2.5f, -5.6f + i * 3.2f, 1.45f + (i & 1) * 2.5f, -0.54f, 120, 200, 238);
    zq(-8, -0.55f, 8, 0, -0.01f, 120, 196, 226);                                     /* tiled inside wall, far side */
    xq(-7.99f, -0.55f, 0, 0, 7, 100, 180, 214); xq(7.99f, -0.55f, 0, 0, 7, 100, 180, 214);
    box(-8.3f, 0, -0.32f, 8.3f, 0.12f, 0.02f, 226, 218, 202);                       /* the coping Tony grinds on */
    box(-8.3f, 0, 0.02f, -7.98f, 0.12f, 7.2f, 226, 218, 202); box(7.98f, 0, 0.02f, 8.3f, 0.12f, 7.2f, 226, 218, 202);
    box(-8.3f, 0, 7.0f, 8.3f, 0.12f, 7.3f, 226, 218, 202);
    /* the house: stone, a gable, a patio of French doors, lit windows */
    box(-15, 0, -19, 15, 7.4f, -12.6f, 168, 146, 118);
    box(-15.6f, 7.4f, -19.4f, 15.6f, 8.2f, -12.0f, 78, 62, 62);
    box(-10, 8.2f, -19, 10, 10.6f, -14, 78, 62, 62);
    box(-3.2f, 0, -12.7f, 3.2f, 3.2f, -12.4f, 220, 214, 200);                          /* patio doors recess */
    for (int i = 0; i < 4; i++) zq(-3.0f + i * 1.55f, 0.1f, -1.75f + i * 1.55f, 3.0f, -12.38f, 250, 232, 160);
    for (int i = 0; i < 4; i++) win(-13.4f + i * 3.0f, 1.2f, -11.7f + i * 3.0f, 3.0f, -12.6f, 1);
    for (int i = 0; i < 4; i++) win(4.7f + i * 2.9f, 1.2f, 6.4f + i * 2.9f, 3.0f, -12.6f, i & 1);
    for (int i = 0; i < 7; i++) win(-12.5f + i * 4.2f, 4.6f, -11.0f + i * 4.2f, 6.2f, -12.6f, (i + 1) % 3);
    box(-4.2f, 0, -12.6f, -3.2f, 3.4f, -11.6f, 128, 110, 92); box(3.2f, 0, -12.6f, 4.2f, 3.4f, -11.6f, 128, 110, 92);   /* stone piers */
    tree(-12.5f, -7.5f, 1.2f); tree(12.8f, -8.0f, 1.3f); tree(-17, 3, 1.4f); tree(18, 5, 1.5f);
    box(-14, 0, -9.4f, 14, 0.9f, -8.8f, 52, 112, 60);                                   /* hedge */
    for (int i = 0; i < 2; i++) {                                                         /* loungers */
        float x = -12.0f + i * 3.2f;
        box(x, 0.28f, -4.2f, x + 0.8f, 0.4f, -2.2f, 236, 236, 232); box(x, 0.4f, -2.2f, x + 0.8f, 1.0f, -1.9f, 236, 236, 232);
        box(x + 0.05f, 0, -4.1f, x + 0.15f, 0.28f, -4.0f, 180, 180, 186); box(x + 0.65f, 0, -2.4f, x + 0.75f, 0.28f, -2.3f, 180, 180, 186);
    }
    box(10.0f, 0, -5.0f, 10.08f, 2.4f, -4.92f, 200, 200, 206); box(8.6f, 2.4f, -6.4f, 11.4f, 2.6f, -3.6f, 190, 60, 52);   /* umbrella */
    box(9.4f, 0.7f, -5.6f, 10.6f, 0.78f, -4.4f, 230, 230, 232);
}
static void geo_club(void)
{
    flat(-11.5f, -6.5f, 12, 8, 0, 66, 18, 28);                                      /* carpet */
    flat(-11.5f, -6.5f, 12, 8, 3.8f, 20, 12, 16);                                   /* ceiling */
    for (int i = 0; i < 9; i++) { float x0 = -11.5f + i * 2.6f; zq(x0, 0, x0 + 2.6f, 3.8f, -6.5f, (i & 1) ? 126 : 100, (i & 1) ? 26 : 20, (i & 1) ? 44 : 36); }   /* back wall */
    zq(-11.5f, 0, 12, 1.1f, -6.44f, 70, 38, 28);                                    /* wainscot */
    xq(12, 0, -6.5f, 3.8f, 8, 100, 24, 40);
    xq(-11.5f, 0, -6.5f, 3.8f, -4.3f, 100, 24, 40); xq(-11.5f, 0, -1.7f, 3.8f, 8, 100, 24, 40); xq(-11.5f, 2.7f, -4.3f, 3.8f, -1.7f, 100, 24, 40);
    box(-11.9f, 0, -4.5f, -11.3f, 2.9f, -4.25f, 40, 22, 20); box(-11.9f, 0, -1.75f, -11.3f, 2.9f, -1.5f, 40, 22, 20); box(-11.9f, 2.7f, -4.5f, -11.3f, 2.9f, -1.5f, 40, 22, 20);   /* door frame */
    xq(-12.6f, 0, -4.5f, 3.0f, -1.5f, 255, 240, 196);                                /* daylight outside the doors */
    flat(-12.6f, -4.5f, -11.5f, -1.5f, 0.0f, 150, 150, 146);
    box(1.6f, 0, -6.4f, 11.6f, 0.5f, -1.0f, 52, 24, 44); flat(1.6f, -6.4f, 11.6f, -1.0f, 0.505f, 132, 70, 104);   /* the stage */
    box(1.6f, 0.4f, -1.04f, 11.6f, 0.5f, -0.99f, 255, 60, 170);                     /* neon edge */
    for (int i = 0; i < 10; i++) zq(1.6f + i, 0.5f, 2.6f + i, 3.4f, -6.45f, (i & 1) ? 150 : 118, 14, (i & 1) ? 46 : 36);    /* velvet curtain */
    box(2.2f, 2.55f, -6.5f, 11.0f, 3.65f, -6.4f, 24, 10, 20);
    sign_text(6.6f, 2.72f, -6.31f, 0.135f, "BADA BING", 255, 80, 170);               /* the neon sign */
    for (int i = 0; i < 2; i++) { float x = 3.2f + i * 6.6f; box(x, 0.5f, -5.4f, x + 0.07f, 3.7f, -5.33f, 214, 218, 226); flat(x - 0.2f, -5.6f, x + 0.27f, -5.13f, 0.58f, 214, 218, 226); }
    box(-10.6f, 0, -6.4f, -3.4f, 1.1f, -5.2f, 92, 52, 30); box(-10.7f, 1.1f, -6.4f, -3.3f, 1.18f, -5.1f, 150, 98, 54);   /* the bar */
    for (int i = 0; i < 7; i++) zq(-10.2f + i * 1.0f, 1.55f, -9.95f + i * 1.0f, 2.0f + (i % 3) * 0.15f, -6.1f, 70 + (i * 60) % 180, 120 + (i * 37) % 120, 60 + (i * 91) % 160);
    box(-10.6f, 1.45f, -6.4f, -3.4f, 1.5f, -6.0f, 90, 60, 40);
    for (int i = 0; i < 4; i++) { float x = -9.4f + i * 1.7f; box(x, 0, -4.6f, x + 0.3f, 0.66f, -4.3f, 40, 22, 20); box(x - 0.05f, 0.66f, -4.65f, x + 0.35f, 0.74f, -4.25f, 190, 40, 50); }
    for (int i = 0; i < 3; i++) { float x = -6.5f + i * 7.5f, z = 1.8f - (i & 1) * 0.9f;   /* tables with red cloths, candles */
        box(x - 0.5f, 0, z - 0.5f, x + 0.5f, 0.76f, z + 0.5f, 170, 30, 44); flat(x - 0.04f, z - 0.04f, x + 0.04f, z + 0.04f, 0.77f, 255, 220, 140); }
    for (int i = 0; i < 4; i++) flat(-8.0f + i * 6.4f, -1.0f, -7.5f + i * 6.4f, -0.5f, 3.7f, 255, 232, 170);   /* spots */
    for (int i = 0; i < 3; i++) flat(2.6f + i * 3.2f, -4.0f + (i & 1) * 1.2f, 4.6f + i * 3.2f, -2.4f + (i & 1) * 1.2f, 0.51f, 214, 120, 200);
}
static void geo_pork(void)
{
    sky_quads();
    flat(-29, 0, 29, 3.4f, 0, 186, 182, 172); flat(-29, 3.4f, 29, 3.7f, 0.04f, 150, 150, 148);       /* sidewalk and curb */
    flat(-29, 3.7f, 29, 29, -0.05f, 54, 56, 62);                                                      /* the street */
    for (int i = 0; i < 7; i++) flat(-28 + i * 8, 14.0f, -24.5f + i * 8, 14.3f, -0.04f, 230, 200, 60);
    box(-7.2f, 0, -8, 5.4f, 5.0f, 0, 144, 74, 58);                                                   /* the store, brick */
    for (int i = 0; i < 14; i++) zq(-7.2f, 0.3f + i * 0.34f, 5.4f, 0.34f + i * 0.34f, 0.06f, 126, 62, 48);   /* brick courses */
    box(-7.4f, 5.0f, -8, 5.6f, 5.4f, 0.35f, 226, 218, 204);                                           /* cornice */
    box(5.6f, 0, -8, 14, 6.4f, 0, 120, 134, 150); box(5.4f, 6.4f, -8, 14.2f, 6.7f, 0.3f, 90, 94, 100);   /* the next house, siding */
    for (int i = 0; i < 3; i++) win(6.8f + i * 2.4f, 3.4f, 7.9f + i * 2.4f, 5.2f, 0.0f, i != 1);
    box(6.4f, 0, 0, 7.8f, 2.6f, 0.2f, 232, 230, 224); zq(6.55f, 0.1f, 7.65f, 2.5f, 0.27f, 96, 66, 44);
    box(-6.5f, 0.8f, -0.1f, -2.1f, 3.0f, 0.2f, 38, 28, 24);                                           /* display window */
    zq(-6.3f, 1.0f, -2.3f, 2.8f, 0.27f, 190, 220, 228); zq(-6.3f, 1.0f, -2.3f, 1.5f, 0.30f, 238, 234, 226);
    for (int i = 0; i < 5; i++) box(-6.0f + i * 0.8f, 1.6f + (i & 1) * 0.3f, 0.32f, -5.75f + i * 0.8f, 2.5f, 0.39f, 170, 52, 52);   /* hanging meats */
    box(-6.5f, 0, -0.05f, -2.1f, 0.8f, 0.25f, 70, 46, 34);
    box(-1.3f, 0, -0.1f, 0.7f, 2.7f, 0.2f, 38, 28, 24); zq(-1.1f, 0.1f, 0.5f, 2.5f, 0.27f, 112, 72, 44); zq(-0.8f, 1.2f, 0.2f, 2.3f, 0.30f, 190, 224, 232);
    box(0.4f, 1.45f, 0.22f, 0.65f, 1.65f, 0.3f, 220, 190, 60);
    for (int i = 0; i < 7; i++) {                                                                     /* striped awning, sloping out over the sidewalk */
        float x0 = -6.8f + i * 1.45f, x1 = x0 + 1.45f; int on = i & 1;
        BIND(0); BEGIN(GL_QUADS); C(on ? 240 : 38, on ? 238 : 124, on ? 232 : 66);
        V(x0, 3.5f, 0.0f); V(x1, 3.5f, 0.0f); V(x1, 2.95f, 1.35f); V(x0, 2.95f, 1.35f);
        V(x0, 2.95f, 1.35f); V(x1, 2.95f, 1.35f); V(x1, 2.65f, 1.35f); V(x0, 2.65f, 1.35f); END();
    }
    box(-5.1f, 3.65f, -0.05f, 2.1f, 4.75f, 0.3f, 236, 230, 214);                                      /* sign board */
    box(-5.2f, 3.6f, -0.1f, 2.2f, 3.67f, 0.34f, 38, 124, 66); box(-5.2f, 4.75f, -0.1f, 2.2f, 4.82f, 0.34f, 38, 124, 66);
    sign_text(-1.5f, 3.9f, 0.38f, 0.108f, "SATRIALE'S", 176, 36, 36);
    box(-7.9f, 0, -0.3f, -7.5f, 3.9f, 0.2f, 140, 100, 70); box(-8.2f, 3.7f, -0.3f, -7.2f, 3.8f, 0.2f, 140, 100, 70);   /* utility pole */
    box(-4.4f, 0, 2.4f, -4.05f, 0.7f, 2.75f, 200, 38, 38); box(-4.5f, 0.7f, 2.35f, -3.95f, 0.8f, 2.8f, 200, 38, 38);   /* fire hydrant */
    box(4.3f, 0, 0.7f, 4.9f, 1.0f, 1.3f, 68, 76, 72);                                                  /* bin */
    box(-3.4f, 0, 0.4f, -1.9f, 0.5f, 1.0f, 130, 94, 60);                                               /* crates */
}
/* What makes each of the four campaign places read as itself: a full-width facade with its big sign on the end the skater
 * faces at spawn, on top of the quarter pipe deck where the ramp cannot hide it (the old rows stood on the ground behind
 * the back wall at the -z end and were covered by the wall and the ramps). Same park physics underneath; only look changes. */
static void level_dress(int which)
{
    #define SX(v) ((v) * KX)
    float qh = PK->qh;
    int zs = cosf(PK->yaw / DEG) >= 0 ? 1 : -1;
    /* WP-7.163: the layers used to sit 1 cm apart in the 5 cm gap behind the railing, under the old 3.4 cm depth
     * step, so every sign flickered against its board. The wall stays at AZ - 0.30, the railing moved in to
     * AZ - 0.62, and the layers now step 4 cm: a sign text is 10 cm off its board and 22 cm off the wall. */
    float wz = zs * (AZ - 0.30f), z1 = zs * (AZ - 0.34f), z2 = zs * (AZ - 0.38f), z3 = zs * (AZ - 0.42f), z4 = zs * (AZ - 0.46f), tz = zs * (AZ - 0.52f);
    txt_mir = zs > 0;
    switch (which & 3) {
    case 0:   /* North Caldwell: the Soprano house front, hedge, lit windows and the pool on the deck */
        zq(-AX, 0, AX, 7.05f, wz, 198, 190, 172);
        zq(-AX, 2.25f, AX, 2.8f, z1, 44, 104, 56);
        for (int i = -1; i <= 1; i += 2) {
            float x0 = i < 0 ? -20.0f : 15.0f, x1 = x0 + 5.0f;
            zq(x0 - 0.25f, 2.55f, x1 + 0.25f, 3.95f, z2, 70, 56, 44);
            zq(x0, 2.8f, x1, 3.7f, z3, 200, 238, 250);
            zq((x0 + x1) * 0.5f - 0.06f, 2.8f, (x0 + x1) * 0.5f + 0.06f, 3.7f, z4, 70, 56, 44);
        }
        sign_text(0, 3.8f, tz, 0.28f, "NORTH CALDWELL", 60, 40, 24);
        if (qh > 0) {                                                    /* the pool on the far corner of the deck */
            float px0 = AX - 12.0f, px1 = AX - 3.0f, pz0 = AZ - 2.1f, pz1 = AZ - 0.72f;
            if (zs < 0) { pz0 = -(AZ - 0.72f); pz1 = -(AZ - 2.1f); }
            flat(px0, pz0, px1, pz1, qh + 0.03f, 46, 138, 204);
            for (int i = 0; i < 3; i++) flat(px0 + 1.0f + i * 2.4f, pz0 + 0.5f + (i & 1) * 0.4f, px0 + 2.2f + i * 2.4f, pz0 + 0.75f + (i & 1) * 0.4f, qh + 0.06f, 120, 200, 238);
        }
        break;
    case 1:   /* Satriale's: brick front, striped awning and a big SATRIALE'S board; hydrant and crates in the park */
        zq(-AX, 0, AX, 7.05f, wz, 144, 74, 58);
        for (int i = 0; i < 8; i++) zq(-AX, 2.28f + i * 0.55f, AX, 2.34f + i * 0.55f, z1, 118, 58, 46);
        for (int i = 0; i < 12; i++) { float x0 = -AX + i * (AX / 6.0f), x1 = x0 + AX / 6.0f; int on = i & 1;
            zq(x0, 2.55f, x1, 3.35f, z2, on ? 240 : 38, on ? 238 : 124, on ? 232 : 66); }
        zq(-11.0f, 3.55f, 11.0f, 5.95f, z3, 236, 230, 214);
        zq(-11.0f, 3.55f, 11.0f, 3.68f, z4, 38, 124, 66); zq(-11.0f, 5.82f, 11.0f, 5.95f, z4, 38, 124, 66);
        sign_text(0, 3.78f, tz, 0.26f, "SATRIALE'S", 176, 36, 36);
        box(SX(-14), 0, 9.6f * KZ, SX(-14) + 0.35f, 0.7f, 9.6f * KZ + 0.35f, 200, 38, 38); prop(SX(-14) - 0.1f, 9.6f * KZ - 0.1f, SX(-14) + 0.45f, 9.6f * KZ + 0.45f, 0.8f); box(SX(-14) - 0.1f, 0.7f, 9.6f * KZ - 0.05f, SX(-14) + 0.45f, 0.8f, 9.6f * KZ + 0.4f, 200, 38, 38);
        box(26.0f, 0, -25.5f, 27.6f, 0.5f, -24.7f, 130, 94, 60); prop(26.0f, -25.5f, 27.6f, -24.7f, 0.5f);
        break;
    case 2:   /* Bada Bing: dark brick, neon lines and the big club sign; velvet rope posts along the side wall */
        zq(-AX, 0, AX, 7.05f, wz, 36, 24, 40);
        for (int i = 0; i < 7; i++) zq(-AX, 3.08f + i * 0.5f, AX, 3.14f + i * 0.5f, z2, 30, 20, 34);
        zq(-AX, 3.12f, AX, 3.24f, z4, 70, 230, 255);
        zq(-AX, 5.98f, AX, 6.1f, z4, 255, 70, 170);
        zq(-10.5f, 3.2f, 10.5f, 5.9f, z3, 24, 10, 20);
        sign_text(0, 3.45f, tz, 0.30f, "BADA BING", 255, 80, 170);
        for (int i = 0; i < 6; i++) { float x = AX - 1.5f, z = -9.0f + i * 3.6f; xq(x, 0, z, 1.0f, z + 0.1f, 214, 176, 60); prop(x - 0.08f, z - 0.08f, x + 0.18f, z + 0.18f, 1.1f); flat(x - 0.1f, z - 0.1f, x + 0.2f, z + 0.2f, 1.1f, 214, 176, 60); }
        box(AX - 1.53f, 0.75f, -9.0f, AX - 1.43f, 0.82f, 9.0f, 170, 20, 40);   /* the rope runs along the side wall now, not across the vert ramp */
        break;
    default:  /* Barone Sanitation: yard wall with its board, dumpsters painted on the wall */
        zq(-AX, 0, AX, 7.05f, wz, 150, 154, 160);
        for (int i = 0; i < 13; i++) { float x = -AX + i * (AX / 6.0f); zq(x, 2.25f, x + 0.12f, 7.05f, z1, 90, 94, 100); }
        zq(-13.0f, 3.15f, 13.0f, 5.75f, z2, 236, 236, 224);
        zq(-13.0f, 3.15f, 13.0f, 3.29f, z3, 40, 120, 70); zq(-13.0f, 5.61f, 13.0f, 5.75f, z3, 40, 120, 70);
        sign_text(0, 3.75f, tz, 0.21f, "BARONE SANITATION", 40, 120, 70);
        for (int i = 0; i < 3; i++) { float x = -31.5f + i * 7.0f; zq(x, 2.15f, x + 4.0f, 3.35f, z2, 44, 124, 66); zq(x, 3.35f, x + 4.0f, 3.55f, z2, 30, 90, 50); }
        break;
    }
    #undef SX
    txt_mir = 0;
}
static int scenes_built;
static void scenes_build(void)
{
    if (scenes_built) return;
    static void (*const G[3])(void) = { geo_pool, geo_club, geo_pork };
    for (int s = 0; s < 3; s++) { rec_pool(scene_pool[s]); rec_begin(); poly(31, 0); BIND(0); G[s](); dl_scene[s + 1] = rec_end(); }
    dl_scene[4] = dl_scene[3];                                   /* the ending's street is the pork store's block, with the car and the gun added live */
    rec_pool(NULL); scenes_built = 1;
}

/* ---- the extras that move: ducks, doors, dancers, Tony's lunch */
static Look dancer_look[2];
static void make_dancers(void)
{
    static const u16 tops[2] = { RGB15(31, 5, 12), RGB15(6, 14, 31) }, hairs[2] = { RGB15(29, 24, 8), RGB15(7, 4, 3) };
    for (int i = 0; i < 2; i++) {
        npc_look(&dancer_look[i], 1, 1, 2, 2, 1, 0, 0, 0, 0, 0.94f, 0.9f);
        Look *d = &dancer_look[i];
        d->top = tops[i]; d->pants = i ? RGB15(8, 8, 14) : RGB15(24, 3, 8); d->boots = RGB15(30, 30, 28); d->accent = RGB15(31, 28, 12);
        d->skin = RGB15(29, 22, 18); d->hair = d->hair2 = hairs[i]; d->hairstyle = i ? HAIR_PONY : HAIR_LONG; d->goatee = 0; d->fem = 1; d->bikini = 1; d->sleeveless = 1; d->pants = d->top;
        build_look(d);
    }
}
static void duck(float x, float y, float z, float yaw, float flap)
{
    glPushMatrix(); glTranslatef(x * SC, y * SC, z * SC); glRotateY(yaw); glScalef(0.75f, 0.75f, 0.75f);
    box(-0.11f, 0, -0.17f, 0.11f, 0.12f, 0.17f, 126, 98, 66); box(-0.1f, 0.1f, -0.15f, 0.1f, 0.14f, 0.0f, 150, 150, 156);
    box(-0.05f, 0.12f, 0.1f, 0.05f, 0.26f, 0.2f, 22, 112, 62); box(-0.035f, 0.15f, 0.2f, 0.035f, 0.18f, 0.29f, 240, 170, 30);
    box(-0.04f, 0.1f, -0.22f, 0.04f, 0.16f, -0.17f, 40, 40, 44);
    for (int s = -1; s <= 1; s += 2) {
        glPushMatrix(); glTranslatef(s * 0.1f * SC, 0.1f * SC, 0); glRotateZ(s * flap);
        if (s > 0) box(0, -0.01f, -0.12f, 0.34f, 0.01f, 0.1f, 112, 88, 60); else box(-0.34f, -0.01f, -0.12f, 0, 0.01f, 0.1f, 112, 88, 60);
        glPopMatrix(1);
    }
    glPopMatrix(1);
}
static const float DUCK_P[6][2] = { { -2.4f, 3.2f }, { -0.9f, 4.6f }, { 0.5f, 2.7f }, { 1.9f, 4.0f }, { 3.3f, 3.0f }, { 1.2f, 5.4f } };
static void extras_pool(void)
{
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(12)); glBindTexture(0, 0);
    for (int i = 0; i < 6; i++) {
        float tk = (DUCK_P[i][0] - 2.6f + 6.5f) / 0.125f + (i & 1) * 3, a = scene_t - tk;
        if (a < 0) { duck(DUCK_P[i][0], -0.5f + 0.02f * sinf(scene_t * 0.12f + i), DUCK_P[i][1], 20 + i * 61, 0); continue; }
        float vx = 0.05f + 0.01f * i, vy = 0.038f + 0.002f * i, vz = -0.045f;
        float x = DUCK_P[i][0] + vx * a * (1 + a * 0.01f), y = -0.4f + vy * a, z = DUCK_P[i][1] + vz * a;
        duck(x, y, z, atan2f(vx, vz) * DEG, 38 * sinf(a * 1.15f + i));
    }
}
static void dancer(int i, float x, float z, float yaw, float ph)
{
    Pose p; memset(&p, 0, sizeof p);
    float t = scene_t * 0.13f + ph, h = dancer_look[i].height;
    p.torso = 3 + 3 * sinf(t * 2); p.bank = 7 * sinf(t); p.hipy = 20 * sinf(t * 0.5f + 1); p.twist = -10 * sinf(t * 0.5f + 1);
    p.sh[0] = 150 + 18 * sinf(t * 1.3f); p.roll[0] = 18; p.el[0] = 15;
    p.sh[1] = 55 + 35 * sinf(t * 1.1f + 2); p.roll[1] = 30 + 10 * sinf(t); p.el[1] = 35;
    solve_legs(&p, h, 0.985f * h, 3 + 5 * sinf(t), 3 - 5 * sinf(t), 6, 0);
    p.py += 0.015f * sinf(t * 2);
    glPushMatrix(); glTranslatef(x * SC, 0.5f * SC, z * SC);
    wr_lod = 1; draw_wrestler(&dancer_look[i], 0, 0, yaw, &p, 9 + i); wr_lod = 0;
    glPopMatrix(1);
}
static void leaf(float hx, float hz, float dir, float ang)
{
    glPushMatrix(); glTranslatef(hx * SC, 0, hz * SC); glRotateY(dir * ang);
    float z0 = dir > 0 ? 0 : -1.37f, z1 = dir > 0 ? 1.37f : 0;
    box(-0.05f, 0, z0, 0.05f, 2.6f, z1, 104, 22, 30);
    float a = dir > 0 ? 0.12f : -1.25f, b = dir > 0 ? 1.25f : -0.12f;
    box(-0.07f, 1.4f, a, 0.07f, 2.4f, b, 238, 214, 150);                                  /* glass panel */
    box(-0.1f, 1.0f, a + (dir > 0 ? 1.0f : 0.1f), 0.1f, 1.08f, a + (dir > 0 ? 1.15f : 0.25f), 214, 176, 60);   /* push bar */
    glPopMatrix(1);
}
static void extras_club(void)
{
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(12)); glBindTexture(0, 0);
    float hit = (scene_t - 11) / 9.0f; if (hit < 0) hit = 0; if (hit > 1) hit = 1;
    float ang = 100.0f * hit * (2 - hit);                      /* doors burst open, fast then slowing */
    leaf(-11.45f, -4.4f, 1, ang); leaf(-11.45f, -1.6f, -1, ang);
    if (scene_t > 11 && scene_t < 40) {                         /* splinters */
        float a = scene_t - 11;
        for (int i = 0; i < 9; i++) {
            float vx = 0.07f + 0.01f * (i % 4), vy = 0.07f + 0.012f * (i % 3), vz = ((i % 5) - 2) * 0.025f;
            float x = -11.4f + vx * a, y = 1.0f + 0.5f * (i % 3) + vy * a - 0.0045f * a * a, z = -3.0f + vz * a;
            if (y < 0.03f) y = 0.03f;
            box(x, y, z, x + 0.12f, y + 0.05f, z + 0.05f, 150, 70, 54);
        }
    }
    dancer(0, 4.6f, -4.3f, 0, 0); dancer(1, 8.6f, -4.3f, 0, 2.4f);
}
static void extras_pork(void)
{
    /* Tony, between bites, in front of the store; the board stands on its nose against the brick */
    float t = (float)((int)scene_t % 150), up = t < 25 ? cs_ease(t / 25) : t < 100 ? 1 : t < 125 ? 1 - cs_ease((t - 100) / 25) : 0;
    float chew = (t >= 25 && t < 100) ? sinf(t * 0.7f) : 0;
    Pose p; memset(&p, 0, sizeof p); float h = skater->height;
    p.torso = 2 + up * 2; p.head = -6 + 3 * chew * up; p.twist = -10;
    p.sh[1] = 14 + 66 * up; p.el[1] = 20 + 80 * up; p.roll[1] = 8 + 10 * up;
    p.sh[0] = 8; p.el[0] = 25; p.roll[0] = 10;
    solve_legs(&p, h, 0.99f * h, 3, 6, 9, 0);
    glPushMatrix(); glTranslatef(2.5f * SC, 0, 1.8f * SC);
    draw_wrestler(skater, 0, 0, 24, &p, 5);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(13)); glBindTexture(0, 0);
    glPushMatrix(); glRotateY(24);                                                        /* sandwich: bread, lettuce, ham, bread */
    glTranslatef((-0.26f + 0.16f * up) * SC, (0.95f + 0.57f * up) * SC, (0.05f + 0.13f * up) * SC);
    box(-0.1f, 0, -0.05f, 0.1f, 0.035f, 0.05f, 214, 164, 84); box(-0.11f, 0.035f, -0.055f, 0.11f, 0.05f, 0.055f, 86, 170, 66);
    box(-0.1f, 0.05f, -0.05f, 0.1f, 0.08f, 0.05f, 220, 110, 118); box(-0.1f, 0.08f, -0.05f, 0.1f, 0.115f, 0.05f, 214, 164, 84);
    glPopMatrix(1);
    glPopMatrix(1);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(14)); glBindTexture(0, 0);
    glPushMatrix(); glTranslatef(3.9f * SC, 0.5f * SC, 0.34f * SC); glRotateY(190); glRotateX(75);
    float sv = board_pitch_extra; board_pitch_extra = 0; draw_board(0); board_pitch_extra = sv;
    glPopMatrix(1);
}
static void scene_extras(void)
{
    if (cs_play) { extras_level_cutscene(); return; }
    if (scene == 1) extras_pool(); else if (scene == 2) extras_club(); else if (scene == 3) extras_pork(); else if (scene == 4) extras_street();
}
static void cs_card(const char *tag, const char *line)
{
    u16 *real = fb; fb = ui_back;
    fill_rect(fb, 0, 0, 256, 192, RGB15(2, 2, 4));
    for (int y = 128; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(3 + (y - 128) / 10, 3, 8));
    for (int i = 0; i < 9; i++) { int x = i * 30, h = 12 + ((i * 37) % 5) * 6;   /* a skyline band under the card */
        fill_rect(fb, x, 128 - h, x + 24, 128, RGB15(5, 5, 9)); }
    draw_text_c(fb, font_big_bin, 128, 24, "TONY SOPRANO", RGB15(31, 31, 31));
    draw_text_c(fb, font_big_bin, 128, 46, "PRO SKATER", RGB15(31, 26, 4));
    fill_rect(fb, 56, 66, 200, 67, RGB15(28, 22, 6));
    if (tag) draw_text_c(fb, font_ui_bin, 128, 74, tag, RGB15(18, 18, 24));
    if (line) draw_text_c(fb, font_big_bin, 128, 96, line, RGB15(31, 20, 8));
    draw_text_c(fb, font_ui_bin, 128, 176, "PRESS ANY BUTTON TO SKIP", RGB15(12, 12, 16));
    fb = real; ui_flip(fb);
}
static void cutscene(void)
{
    load_park(); build_park(); set_sk_look(); scenes_build(); boot_park = CAMP_I + 1;
    letters = 127; bail_t = 0; grab = 0; manual = 0; grind = -1; crouch = 0; air = 0; spin = 0;
    board_reset(); sk_m.init = 0; pitch_s = roll_s = 0; push_t = 0; vy = 0; vert = 0;
    input_scan(); swiWaitForVBlank(); input_scan();   /* settle the key edge state: the first scan after boot reports every key as new */
    const char *tag = "GLORIFIED CREW", *line = "NORTH CALDWELL";
    cam_on = 1; hide_rider = 0;
    for (int t = 0; t < CS_LEN; t++) {
        if (t < CS_POOL) {                                        /* shot 1: Tony grinds the pool coping, the ducks scatter */
            float u = (float)t; scene = 1; scene_t = u;
            sx = -6.5f + u * 0.125f; sz = -0.15f; sy = 0.12f; yaw = 90; yawvis = 90; spd = 0.125f;
            air = 0; air_t = 0; manual = 0; grind = 0; gtype = 0; gbal = 0.3f * sinf(u * 0.2f); bail_t = 0;
            float tx = 0.42f * sx;
            cam_t[0] = tx; cam_t[1] = 0.9f; cam_t[2] = 0;
            cam_p[0] = tx + 0.8f; cam_p[1] = 1.9f; cam_p[2] = 6.4f;
            tag = "GLORIFIED CREW"; line = "THE POOL";
        } else {                                                  /* shot 2: through the Bada Bing doors, kickflip onto the stage */
            float u = (float)(t - CS_POOL); scene = 2; scene_t = u;
            if (t == CS_POOL) { board_reset(); sk_m.init = 0; grind = -1; sfx_noise(300, 60); }
            yaw = 90; yawvis = 90; sz = -2.2f; grind = -1; manual = 0; bail_t = 0;
            if (u < 77) sx = -14.5f + u * 0.27f; else sx = 6.4f + (u - 77) * 0.18f;
            spd = u < 77 ? 0.12f : 0.07f;
            if (sx >= -0.6f && sx < 6.4f) {
                float fr = (sx + 0.6f) / 7.0f; air = 1; air_t = (int)(fr * 27); sy = 0.5f * fr + 1.35f * sinf(3.14159f * fr);
                if ((int)u == 53) { bt[2] = 360; sfx_blip(560, 50); }
            } else { air = 0; air_t = 0; sy = sx >= 6.4f ? 0.5f : 0; if ((int)u == 78) { board_reset(); sfx_blip(300, 60); } }
            if ((int)u == 11) sfx_noise(500, 70);
            float e = cs_ease(u / 90.0f), tx = cs_lerp(-8.5f, 5.0f, e), shake = (u >= 11 && u < 19) ? 0.09f * sinf(u * 3) * (19 - u) / 8 : 0;
            cam_t[0] = tx; cam_t[1] = 1.3f + shake; cam_t[2] = -3.5f; cam_p[0] = tx + 3.0f * (1 - e); cam_p[1] = 2.0f; cam_p[2] = 7.0f;
            line = "THE BADA BING";
        }
        sfx_loop(0, 0, 0);
        skate_draw();
        cs_card(tag, line);
        swiWaitForVBlank(); frame++;
        input_scan();
        if (keys_down() & (KEY_A | KEY_B | KEY_START | KEY_X | KEY_Y | KEY_L | KEY_R)) break;
    }
    sfx_loop(0, 0, 0);
    scene = 0; cam_on = 0; hide_rider = 0;
    air = 0; grind = -1; grab = 0; manual = 0; board_reset(); vy = 0; spd = 0; mbal = 0; sy = 0;
    /* no two-note blip here: the level's own song is the sound of the start */
}


/* ---------------------------------------------------------------- level-opening cut scenes (WP-7.141)
 * Every campaign level opens with a short scene starring Tony and that level's friend:
 *   1 North Caldwell  - Chris asks Tony to help find the money the wind blew all over town
 *   2 Satriale's      - Junior asks Tony to bring him some gabagool from the pork store
 *   3 Bada Bing       - Paulie asks Tony to help collect money so they can go to the club
 *   4 Waste Management - Vito offers Tony all his money for the last 5 pieces of gabagool
 * The recorded sets are reused (scene 1 pool/lawn, scene 2 club, scene 3 pork store street); the skater is hidden
 * and two actors plus the props are drawn live from extras_level_cutscene(). The bottom screen shows the speaker's
 * photo portrait (cropped from the owner's cut scene photos) and line: A / touch = next line, B / START = skip the
 * whole scene; lines also advance on their own. */
typedef struct { unsigned char who; const char *text; } CsTalk;   /* who: 0 the lead skater, 1 the level's friend (WP-7.150) */
static const CsTalk CS_TALK[4][4] = {
    { { 1, "TONY! THE WIND BLEW MY MONEY ALL OVER NORTH CALDWELL!" },
      { 1, "HELP ME FIND IT! THE CASH ROLLS ARE BLOWING EVERYWHERE!" },
      { 0, "RELAX, CHRISSY. WE'LL PICK UP EVERY LAST DOLLAR." },
      { 0, "GRAB THE MONEY AND SKATE. LET'S GO!" } },
    { { 1, "TONY! GO TO THE PORK STORE AND GET ME SOME GABAGOOL." },
      { 1, "THE GOOD STUFF. NOT THAT SLICED CRAP FROM THE SUPERMARKET." },
      { 0, "HOW MUCH DO YOU WANT, UNCLE JUNIOR?" },
      { 1, "ENOUGH FOR MY SANDWICH. NOW GO! FIVE SLICES!" } },
    { { 1, "TONY, I NEED YOUR HELP COLLECTING SOME MONEY." },
      { 1, "THE CASH ROLLS ARE ON THE STREET. WE NEED EVERY DOLLAR." },
      { 0, "SO WHAT'S THE PLAN, PAULIE?" },
      { 1, "WE GET THE MONEY, THEN WE GO TO THE BADA BING. HEH HEH!" } },
    { { 1, "TONY, I'LL GIVE YOU ALL MY MONEY FOR THE LAST 5 GABAGOOL." },
      { 1, "I HAVE TO HAVE IT. I'M HUNGRY, TONY!" },
      { 0, "ALL YOUR MONEY? FOR FIVE SLICES?" },
      { 1, "EVERY DOLLAR I HAVE! IT'S A DEAL!" } },
};
static const char *const CS_FRIEND[4] = { "CHRIS", "JUNIOR", "PAULIE", "VITO" };
static const char *const CS_LVL[9] = { "LEVEL 1 - NORTH CALDWELL", "LEVEL 2 - SATRIALE'S", "LEVEL 3 - BADA BING", "LEVEL 4 - WASTE MANAGEMENT",
    "LEVEL 5 - MALL", "LEVEL 6 - NEW JERSEY STATE PEN", "LEVEL 7 - MOUNTAIN TRAIL", "LEVEL 8 - MOVIE THEATER", "LEVEL 9 - LEATHER AND LACE" };
static const unsigned char CS_FACE[4] = { 3, 1, 2, 4 };
/* WP-7.150: when an unlockable skater (1 Junior .. 6 Feech) plays one of the first four levels, he or she is the lead and
 * Tony (0) is the friend, so the friend's lines must not call him Tony. who 1 = the level's friend, who 0 = the lead. */
static const CsTalk CS_ALT[7][4] = {
    { { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } },
    { { 1, "JUNIOR! YOU'RE UP. LET'S SEE WHAT YOU CAN DO." },
      { 1, "THE WHOLE CREW IS WATCHING. GO GET IT!" },
      { 0, "WATCH THIS, TONY. I'LL SHOW YOU HOW IT'S DONE." },
      { 0, "NO MORE TALK. LET'S SKATE!" } },
    { { 1, "PAULIE! YOU'RE UP. SHOW US SOME STYLE." },
      { 1, "THE CREW IS COUNTING ON YOU. GO GET IT!" },
      { 0, "HEH HEH. RELAX, TONY. I GOT THIS." },
      { 0, "LET'S SKATE!" } },
    { { 1, "CHRIS! YOU'RE UP. LET'S SEE SOME MOVES." },
      { 1, "DON'T KEEP THE CREW WAITING. GO!" },
      { 0, "ALRIGHT, ALRIGHT. WATCH ME, TONY." },
      { 0, "LET'S SKATE!" } },
    { { 1, "VITO! YOU'RE UP. SHOW US WHAT YOU GOT." },
      { 1, "THE CREW IS WATCHING. GO GET IT!" },
      { 0, "OKAY, TONY. I'LL DO MY BEST." },
      { 0, "LET'S SKATE!" } },
    { { 1, "ADRIANA! YOU'RE UP. SHOW THEM HOW IT'S DONE." },
      { 1, "THE WHOLE CREW IS WATCHING. GO GET IT!" },
      { 0, "I'LL SHOW YOU, TONY. WATCH THIS." },
      { 0, "LET'S SKATE!" } },
    { { 1, "FEECH! YOU'RE UP. SHOW US SOME OLD-SCHOOL MOVES." },
      { 1, "THE CREW IS COUNTING ON YOU. GO GET IT!" },
      { 0, "OLD SCHOOL? I'LL SHOW YOU, TONY." },
      { 0, "LET'S SKATE!" } },
};
/* two-line intros for the four new levels (5..8): the level's owner speaks first, then the lead skater (or Tony) */
static const char *const CS_NEW_OWN[4] = {
    "HEY TONY! THIS IS THE NEW JERSEY STATE PEN. SKATE MY POOL!",
    "HEY TONY! THE MOUNTAIN TRAIL IS OPEN. WATCH FOR THE SNOW!",
    "TONY! THE MOVIE THEATER IS SHOWING MY DEBUT!",
    "TONY! WELCOME TO LEATHER AND LACE!" };
static const char *const CS_NEW_LEAD[4] = {
    "DRAINED POOL, WEIGHT BENCH, SNIPERS. LET'S GO!",
    "LOGS, GUARDRAILS AND POISON IVY. LET'S GO!",
    "CHRIS'S DEBUT, FILM REELS AND AN AUDIENCE. LET'S GO!",
    "DANCE FLOOR BONUS AND A BIG STAGE. LET'S GO!" };
static Look cs_look[2];
static int cs_lead, cs_talkwho, cs_owner;   /* who is the lead, who speaks this line, which unlockable owns the level */

/* live props: a wind-blown bill, a cash roll and a slice of gabagool */
static void cs_bill(float x, float y, float z, float ry, float rx, float rz)
{
    glPushMatrix(); glTranslatef(x * SC, y * SC, z * SC); glRotateY(ry); glRotateX(rx); glRotateZ(rz);
    box(-0.24f, -0.014f, -0.115f, 0.24f, 0.014f, 0.115f, 66, 148, 84);
    box(-0.19f, -0.018f, -0.065f, 0.19f, 0.018f, 0.065f, 214, 224, 188);
    box(-0.08f, -0.020f, -0.04f, 0.08f, 0.020f, 0.04f, 38, 120, 66);
    glPopMatrix(1);
}
static void cs_roll(float x, float y, float z, float ry)
{
    glPushMatrix(); glTranslatef(x * SC, y * SC, z * SC); glRotateY(ry);
    box(-0.20f, -0.06f, -0.12f, 0.20f, 0.06f, 0.12f, 36, 170, 74);
    box(-0.21f, -0.025f, -0.13f, 0.21f, 0.025f, 0.13f, 238, 232, 206);
    box(-0.12f, 0.06f, -0.08f, 0.12f, 0.085f, 0.08f, 22, 120, 54);
    glPopMatrix(1);
}
static void cs_slice(float x, float y, float z, float ry, float rx)
{
    glPushMatrix(); glTranslatef(x * SC, y * SC, z * SC); glRotateY(ry); glRotateX(rx);
    box(-0.34f, -0.03f, -0.21f, 0.34f, 0.03f, 0.21f, 214, 64, 78);
    box(-0.21f, 0.03f, -0.035f, 0.23f, 0.05f, 0.035f, 250, 226, 214);
    box(-0.27f, 0.03f, 0.09f, 0.10f, 0.05f, 0.14f, 250, 226, 214);
    glPopMatrix(1);
}
/* a standing actor: talks with the right hand, idles with a slight sway and head turn */
static void cs_actor(const Look *lk, float x, float z, float yaw, int talking, float t, float seed)
{
    Pose p; memset(&p, 0, sizeof p);
    float h = lk->height, sw = sinf(t * 0.055f + seed), wave = 0.5f + 0.5f * sinf(t * 0.24f + seed);
    p.torso = 2 + 1.4f * sw;
    p.head = talking ? -3 + 6 * sinf(t * 0.32f + seed) : 2 * sw;
    p.twist = talking ? 6 * sinf(t * 0.15f + seed) : 0;
    p.bank = 1.2f * sw;
    p.sh[1] = talking ? 34 + 44 * wave : 6;
    p.roll[1] = talking ? 14 : 7;
    p.el[1] = talking ? 66 + 22 * sinf(t * 0.24f + seed) : 14;
    p.sh[0] = 5; p.roll[0] = 8; p.el[0] = 14;
    solve_legs(&p, h, 0.985f * h, 3 + 2 * sw, 6 - 2 * sw, 8, 0);
    p.py += 0.012f * sinf(t * 0.11f + seed);
    glPushMatrix(); glTranslatef(x * SC, 0, z * SC);
    draw_wrestler(lk, 0, 0, yaw, &p, seed < 3 ? 5 : 6);
    glPopMatrix(1);
}
static void extras_level_cutscene(void)
{
    float t = (float)cs_t;
    int lvl = cs_mode - 1; if (lvl < 0) lvl = 0; if (lvl > 3) lvl = 1;
    int talking = cs_talkwho;
    float x0 = -0.52f, x1 = 0.52f, z0 = 2.45f, z1 = 2.45f, yaw0 = 38, yaw1 = -38;   /* turned to each other, both facing the camera */
    if (lvl == 0) z0 = z1 = 8.85f;
    else if (lvl == 2) { x0 = 2.35f; x1 = 3.65f; }
    int sv = wr_lod; wr_lod = 0;                                  /* full detail for the close camera */
    if (lvl == 0) {                                              /* North Caldwell: money blown across the lawn */
        for (int i = 0; i < 20; i++) {
            float u = 1.2f + (i * 1.7f + t * (0.075f + 0.012f * (i % 3))) ; u = u - 12.5f * (int)(u / 12.5f);
            float x = -5.6f + u;
            float y = 0.65f + 0.32f * (i % 4) + 0.26f * sinf(t * 0.11f + i * 1.3f);
            float z = 6.4f + (i % 5) * 0.85f + 0.22f * sinf(t * 0.07f + i);
            cs_bill(x, y, z, i * 53 + t * (4.0f + i % 3), 35 * sinf(t * 0.13f + i * 0.9f), 25 * cosf(t * 0.09f + i));
        }
        cs_roll(-2.2f, 1.0f + 0.12f * sinf(t * 0.10f), 7.6f, t * 60);
        cs_roll(2.4f, 1.25f + 0.12f * sinf(t * 0.10f + 1.7f), 7.9f, -t * 50);
    } else if (lvl == 1) {                                       /* Satriale's: five slices of gabagool over the pair */
        for (int i = 0; i < 5; i++) {
            float x = -1.2f + i * 0.6f, y = 2.02f + 0.10f * sinf(t * 0.08f + i * 1.2f);
            cs_slice(x, y, 1.5f + 0.14f * sinf(t * 0.07f + i), t * 2.5f + i * 70, 22 + 14 * sinf(t * 0.09f + i));
        }
    } else if (lvl == 2) {                                       /* Bada Bing: cash rolls and blowing bills */
        for (int i = 0; i < 4; i++) cs_roll(0.9f + i * 1.05f, 1.08f + 0.12f * sinf(t * 0.10f + i), 1.35f + 0.12f * i, t * 50 + i * 40);
        for (int i = 0; i < 12; i++) {
            float u = 0.4f + (i * 1.6f + t * 0.09f); u = u - 7.5f * (int)(u / 7.5f);
            cs_bill(0.3f + u, 1.25f + 0.28f * (i % 3) + 0.2f * sinf(t * 0.1f + i), 2.9f + (i % 4) * 0.4f,
                    i * 41 + t * 3.5f, 30 * sinf(t * 0.12f + i), 22 * cosf(t * 0.08f + i));
        }
    } else {                                                     /* Waste Management: Vito's cash for five gabagool */
        for (int i = 0; i < 5; i++) {
            float x = -1.2f + i * 0.6f, y = 2.02f + 0.10f * sinf(t * 0.08f + i * 1.2f);
            cs_slice(x, y, 1.5f + 0.14f * sinf(t * 0.07f + i), t * 2.5f + i * 70, 22 + 14 * sinf(t * 0.09f + i));
        }
        for (int i = 0; i < 3; i++)                                  /* the offer: a fan of bills held out by Vito */
            cs_bill(0.02f + i * 0.07f, 1.28f + 0.02f * sinf(t * 0.08f + i) + i * 0.035f, 2.78f, -18 + i * 18, -12 + i * 8, -8 + i * 8);
        cs_roll(1.25f, 1.16f + 0.06f * sinf(t * 0.09f), 2.78f, 20);
    }
    cs_actor(&cs_look[0], x0, z0, yaw0, !talking, t, 0);
    cs_actor(&cs_look[1], x1, z1, yaw1, talking, t, 5);
    wr_lod = sv;
}
static void cs_draw_wrapped(const char *s, int x, int y, int maxpx, u16 col)
{
    char line[80], word[20]; int n = 0;
    while (*s) {
        while (*s == ' ') s++;
        int wl = 0; while (*s && *s != ' ' && wl < 18) word[wl++] = *s++;
        word[wl] = 0;
        char test[100]; int tn = 0;
        for (int i = 0; i < n; i++) test[tn++] = line[i];
        if (n) test[tn++] = ' ';
        for (int i = 0; i < wl; i++) test[tn++] = word[i];
        test[tn] = 0;
        if (n && text_width(font_ui_bin, test) > maxpx) {
            line[n] = 0; draw_text(fb, font_ui_bin, x, y, line, col); y += 11; n = 0;
        }
        if (n) line[n++] = ' ';
        for (int i = 0; i < wl; i++) line[n++] = word[i];
    }
    if (n) { line[n] = 0; draw_text(fb, font_ui_bin, x, y, line, col); }
}
static void cs_dialog_paint(const char *title, const char *speaker, int face, int tony, const char *text, int li, int n)
{
    u16 *real = fb; fb = ui_back;
    if (face < 0 || face > 6) face = 0;
    fill_rect(fb, 0, 0, 256, 192, RGB15(2, 2, 5));
    fill_rect(fb, 0, 0, 256, 21, RGB15(20, 15, 4));
    fill_rect(fb, 0, 21, 256, 22, RGB15(31, 26, 8));
    draw_text_c(fb, font_big_bin, 128, 4, "TONY SOPRANO PRO SKATER", RGB15(31, 26, 6));
    draw_text_c(fb, font_ui_bin, 128, 27, title, RGB15(24, 24, 28));
    fill_rect(fb, 6, 39, 110, 143, tony ? RGB15(28, 22, 5) : RGB15(14, 18, 24));
    fill_rect(fb, 8, 41, 108, 141, RGB15(5, 5, 8));
    { const unsigned short *por = SKPORTRAIT_TAB[face];
      for (int y = 0; y < SKPORTRAIT_W; y++) for (int x = 0; x < SKPORTRAIT_W; x++)
          fb[(45 + y) * 256 + 12 + x] = por[y * SKPORTRAIT_W + x] | 0x8000; }
    fill_rect(fb, 114, 39, 250, 59, RGB15(13, 10, 5));
    draw_text(fb, font_big_bin, 119, 43, speaker, tony ? RGB15(31, 26, 6) : RGB15(20, 27, 31));
    fill_rect(fb, 228, 44, 248, 54, RGB15(8, 8, 12));
    { char pg[8]; pg[0] = '0' + (li + 1); pg[1] = '/'; pg[2] = '0' + n; pg[3] = 0; draw_text_c(fb, font_ui_bin, 238, 45, pg, RGB15(26, 26, 30)); }
    cs_draw_wrapped(text, 116, 65, 130, RGB15(29, 29, 31));
    fill_rect(fb, 0, 152, 256, 153, RGB15(31, 26, 8));
    draw_text_c(fb, font_ui_bin, 128, 163, "A: NEXT LINE    B: SKIP SCENE", RGB15(24, 22, 12));
    fb = real; ui_flip(fb);
}
static void level_cutscene(int lvl)
{
    if (!CAMP_N || lvl < 0 || lvl >= 9 || lvl == 4) return;   /* the mall has no cut scene */
    int is_new = lvl >= 5;
    cs_owner = is_new ? lvl - 4 : CS_FACE[lvl];              /* 1 Junior .. 4 Vito; the new levels are owned by 5..8 -> 1..4 */
    cs_lead = (skater_sel > 0 && skater_sel <= 6 && skater_sel != cs_owner) ? skater_sel : 0;   /* playing the owner's own level puts Tony in the lead */
    set_sk_look();                                 /* clears the display-list pool and keeps the skater pointer valid */
    crew_style(&cs_look[0], cs_lead); build_look(&cs_look[0]);
    crew_style(&cs_look[1], cs_owner); build_look(&cs_look[1]);
    scenes_build();
    letters = 127; bail_t = 0; grab = 0; manual = 0; grind = -1; crouch = 0; air = 0; spin = 0;
    board_reset(); sk_m.init = 0; pitch_s = roll_s = 0; push_t = 0; vy = 0; vert = 0;
    hide_rider = 1; cam_on = 1; scene = lvl == 0 ? 1 : lvl == 2 ? 2 : 3;
    if (scene == 1)      { cam_p[0] = 0.45f; cam_p[1] = 1.58f; cam_p[2] = 13.2f; cam_t[0] = 0.15f; cam_t[1] = 1.10f; cam_t[2] = 8.85f; }
    else if (scene == 2) { cam_p[0] = 3.30f; cam_p[1] = 1.60f; cam_p[2] = 7.60f; cam_t[0] = 3.05f; cam_t[1] = 1.10f; cam_t[2] = 2.45f; }
    else                 { cam_p[0] = 0.10f; cam_p[1] = 1.38f; cam_p[2] = 8.20f; cam_t[0] = 0.00f; cam_t[1] = 1.85f; cam_t[2] = 0.00f; }
    cs_play = 1; cs_mode = lvl + 1;
    for (int i = 0; i < 40; i++) {                 /* let the button that chose the menu item come up first */
        input_scan(); if (!(keys_held() & (KEY_A | KEY_B | KEY_START | KEY_TOUCH))) break; swiWaitForVBlank();
    }
    int nline = is_new ? 2 : 4, skip = 0;
    for (int li = 0; li < nline && !skip; li++) {
        const CsTalk *tk;
        if (is_new) { static CsTalk nt; nt.who = li == 0 ? 1 : 0; nt.text = li == 0 ? CS_NEW_OWN[lvl - 5] : CS_NEW_LEAD[lvl - 5]; tk = &nt; }
        else if (cs_lead == 0) tk = &CS_TALK[lvl][li];
        else tk = &CS_ALT[cs_lead][li];
        cs_talkwho = tk->who; cs_line = li; cs_t = 0;
        int face = tk->who == 1 ? cs_owner : cs_lead;
        const char *speaker = face == 0 ? "TONY" : SKN[face];
        for (int t = 0; t < 110; t++) {
            cs_t = t; scene_t = (float)t;
            skate_draw();
            cs_dialog_paint(CS_LVL[lvl], speaker, face, face == 0, tk->text, li, nline);
            swiWaitForVBlank(); frame++;
            input_scan(); u32 kd = keys_down();
            if (kd & (KEY_B | KEY_START)) { skip = 1; break; }
            if (kd & (KEY_A | KEY_TOUCH)) break;
        }
        if (!skip && li < nline - 1) sfx_blip(700, 30);
    }
    for (int i = 0; i < 20; i++) {                 /* do not pass a held A/B into the first frames of the level */
        input_scan(); if (!(keys_held() & (KEY_A | KEY_B | KEY_START | KEY_TOUCH))) break; swiWaitForVBlank();
    }
    cs_play = 0; cs_mode = 0; scene = 0; cam_on = 0; hide_rider = 0;
    air = 0; grind = -1; grab = 0; manual = 0; board_reset(); vy = 0; spd = 0; mbal = 0; sy = 0;
}

/* ---------------------------------------------------------------- the ending
 * Shown once every one of the four neighbourhoods has had all seven letters and all the gabagool collected.
 * Scene 4 is the pork store's street, with the car, the gun, the carton and the bullet drawn live from scene_t. */
#define EN_CAR 110.0f
#define EN_FIRE 170.0f
#define EN_CART 364.0f
#define EN_HIT 400.0f
#define EN_SHOT 540
#define EN_FLASH 84
#define EN_BX (-0.172f)
#define EN_TZ 2.0f                          /* Tony stands on the sidewalk at z = 2, facing the street (+z) */
static float en_bz(float t)                  /* bullet z: leaves the muzzle at 6.15 and slows right down as it reaches the carton and then the shoulder */
{
    float g = (t - EN_FIRE) / (EN_HIT - EN_FIRE); g = g < 0 ? 0 : g > 1 ? 1 : g;
    return 6.15f + (2.02f - 6.15f) * (1 - (1 - g) * (1 - g));
}
static void carton(float t_hole)
{
    box(-0.05f, -0.09f, -0.04f, 0.05f, 0.09f, 0.04f, 250, 250, 246);
    box(-0.052f, -0.035f, -0.042f, 0.052f, 0.05f, 0.042f, 255, 140, 20);
    box(-0.05f, 0.09f, -0.016f, 0.05f, 0.125f, 0.016f, 240, 240, 236);
    box(-0.02f, -0.005f, 0.0415f, 0.02f, 0.03f, 0.0435f, 255, 214, 60);                          /* a little sun on the label */
    if (t_hole >= 0) { box(-0.012f, 0.0f, 0.04f, 0.012f, 0.024f, 0.046f, 20, 12, 8); box(-0.012f, 0.0f, -0.046f, 0.012f, 0.024f, -0.04f, 20, 12, 8); }
}
static void extras_street(void)
{
    float t = scene_t;
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(12)); glBindTexture(0, 0);
    /* ---- the car: a long black sedan pulling up to the kerb, nose to -x, windows toward the sidewalk */
    float e = t / EN_CAR; if (e > 1) e = 1; e = 1 - (1 - e) * (1 - e);
    float cx = 18.0f + (0.03f - 18.0f) * e, cz = 8.0f;
    box(cx - 2.3f, 0.32f, cz - 0.95f, cx + 2.3f, 0.95f, cz + 0.95f, 14, 14, 18);
    box(cx - 0.9f, 0.95f, cz - 0.85f, cx + 1.4f, 1.5f, cz + 0.85f, 18, 18, 24);
    box(cx - 0.8f, 1.02f, cz - 0.87f, cx + 0.1f, 1.44f, cz + 0.87f, 70, 90, 110); box(cx + 0.4f, 1.02f, cz - 0.87f, cx + 1.3f, 1.44f, cz + 0.87f, 70, 90, 110);
    box(cx - 2.31f, 0.5f, cz - 0.85f, cx - 2.29f, 0.7f, cz - 0.5f, 255, 250, 200); box(cx - 2.31f, 0.5f, cz + 0.5f, cx - 2.29f, 0.7f, cz + 0.85f, 255, 250, 200);
    box(cx + 2.29f, 0.55f, cz - 0.85f, cx + 2.31f, 0.7f, cz - 0.5f, 200, 20, 20); box(cx + 2.29f, 0.55f, cz + 0.5f, cx + 2.31f, 0.7f, cz + 0.85f, 200, 20, 20);
    box(cx - 2.31f, 0.32f, cz - 0.95f, cx + 2.31f, 0.4f, cz + 0.95f, 150, 150, 156);
    for (int i = 0; i < 4; i++) { float wx = cx + ((i & 1) ? 1.4f : -1.4f), wz = cz + ((i & 2) ? 0.95f : -0.95f); box(wx - 0.38f, 0, wz - 0.12f, wx + 0.38f, 0.52f, wz + 0.12f, 8, 8, 8); }
    /* ---- the arm and the gun, out of the near window */
    if (t >= 128) {
        float x = cs_ease((t - 128) / 20.0f), gx = cx - 0.2f, z0 = cz - 0.95f - 0.55f * x;
        box(gx - 0.1f, 1.18f, cz - 0.95f, gx + 0.1f, 1.36f, cz - 0.6f, 20, 20, 26);                    /* sleeve */
        box(gx - 0.06f, 1.22f, z0, gx + 0.06f, 1.34f, cz - 0.95f, 214, 160, 124);                      /* hand */
        box(gx - 0.03f, 1.30f, z0 - 0.4f, gx + 0.03f, 1.42f, z0 + 0.02f, 24, 24, 28);                   /* pistol */
        if (t >= EN_FIRE && t < EN_FIRE + 5) { float zf = z0 - 0.4f; box(gx - 0.14f, 1.26f, zf - 0.3f, gx + 0.14f, 1.46f, zf, 255, 240, 140); box(gx - 0.05f, 1.33f, zf - 0.5f, gx + 0.05f, 1.39f, zf, 255, 255, 255); }
    }
    /* ---- Tony: board in the left hand, carton of orange juice in the right */
    float u = 0.55f, head = 0;
    if (t < 100) { float d = t < 30 ? t / 30 : t < 70 ? 1 : cs_ease((100 - t) / 30); u = 0.55f + 0.45f * cs_ease(d); head = -8 * cs_ease(d); }
    float rc = t < EN_HIT ? 0 : cs_ease((t - EN_HIT) / 36.0f);                                       /* recoil from the hit */
    Pose p; memset(&p, 0, sizeof p); float h = skater->height;
    p.torso = 2 + u * 2 + 14 * rc; p.head = head - 6 * rc; p.twist = -8 - 38 * rc; p.bank = 14 * rc; p.hipy = -6 * rc;
    p.sh[1] = 14 + 66 * u + 40 * rc; p.el[1] = 20 + 80 * u - 30 * rc; p.roll[1] = 8 + 10 * u;
    p.sh[0] = 6; p.el[0] = 16; p.roll[0] = 8 + 4 * rc;
    solve_legs(&p, h, 0.99f * h - 0.05f * rc, 3 + 6 * rc, 6 - 4 * rc, 9, 0);
    glPushMatrix(); glTranslatef(0, 0, EN_TZ * SC);
    glPushMatrix(); glRotateY(25 * rc); draw_wrestler(skater, 0, 0, 0, &p, 5);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(14)); glBindTexture(0, 0);
    glPushMatrix(); glTranslatef(0.36f * SC, 0.62f * SC, 0.03f * SC); glRotateX(82); glRotateZ(4);        /* the board, hanging from the left hand */
    float sv = board_pitch_extra; board_pitch_extra = 0; draw_board(0); board_pitch_extra = sv;
    glPopMatrix(1);
    glPopMatrix(1);
    glPopMatrix(1);
    /* ---- the carton, in the right hand until the bullet goes through it, then flung away */
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(13)); glBindTexture(0, 0);
    float cxw = EN_BX + 0.0f, cyw = 0.95f + 0.57f * u + 0.07f, czw = EN_TZ + 0.05f + 0.13f * u;
    if (t >= EN_HIT) { float a = t - EN_HIT; cxw -= 0.003f * a; cyw += 0.004f * a - 0.00009f * a * a; czw += 0.004f * a; if (cyw < 0.1f) cyw = 0.1f; }
    glPushMatrix(); glTranslatef(cxw * SC, cyw * SC, czw * SC);
    if (t >= EN_HIT) { glRotateZ((t - EN_HIT) * 3); glRotateX((t - EN_HIT) * 1.6f); }
    carton(t >= EN_CART ? 1.0f : -1.0f);
    glPopMatrix(1);
    /* ---- the juice, thrown out of the carton in slow motion */
    if (t >= EN_CART) {
        float a = t - EN_CART;
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(15)); glBindTexture(0, 0);
        for (int i = 0; i < 26; i++) {
            float an = i * 2.399f, r = 0.006f + 0.0035f * (i % 6), vz = -0.008f - 0.0016f * (i % 5);
            float x = EN_BX + cosf(an) * r * a, y = (cyw) + sinf(an) * r * a - 0.000045f * a * a, z = EN_TZ + 0.18f + vz * a;
            if (y < 0.05f) y = 0.05f;
            box(x - 0.025f, y - 0.025f, z - 0.025f, x + 0.025f, y + 0.025f, z + 0.025f, i & 1 ? 255 : 255, i & 1 ? 150 : 190, i & 1 ? 20 : 40);
        }
    }
    /* ---- the bullet, with a thin tracer behind it */
    if (t >= EN_FIRE && t < EN_HIT) {
        float bz = en_bz(t), by = 1.36f - 0.03f * (6.15f - bz) / 4.13f;
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(16)); glBindTexture(0, 0);
        box(EN_BX - 0.035f, by - 0.035f, bz - 0.09f, EN_BX + 0.035f, by + 0.035f, bz + 0.09f, 240, 190, 60);
        box(EN_BX - 0.012f, by - 0.012f, bz, EN_BX + 0.012f, by + 0.012f, bz + 0.5f, 255, 240, 200);
    }
    /* ---- the hit: a flash on the shoulder, then red */
    if (t >= EN_HIT && t < EN_HIT + 60) {
        float a = t - EN_HIT, r = 0.03f + 0.012f * a;
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(17)); glBindTexture(0, 0);
        if (a < 6) box(EN_BX - 0.2f, 1.18f, EN_TZ - 0.2f, EN_BX + 0.2f, 1.58f, EN_TZ + 0.2f, 255, 255, 230);
        for (int i = 0; i < 12; i++) { float an = i * 0.52f; float x = EN_BX - 0.1f + cosf(an) * r, y = 1.38f + sinf(an) * r * 0.8f - 0.00025f * a * a, z = EN_TZ - 0.05f - 0.004f * a; box(x - 0.02f, y - 0.02f, z - 0.02f, x + 0.02f, y + 0.02f, z + 0.02f, 150, 10, 12); }
    }
}
static void cs_black(void) { u16 *real = fb; fb = ui_back; fill_rect(fb, 0, 0, 256, 192, RGB15(0, 0, 0)); fb = real; ui_flip(fb); }
static void ending(void)
{
    mus_stop(); ending_on = 1; g_bw = 0;
    load_park(); build_park(); set_sk_look(); scenes_built = 0; scenes_build();
    letters = 127; bail_t = 0; grab = 0; manual = 0; grind = -1; crouch = 0; air = 0; spin = 0; board_reset(); sk_m.init = 0; vy = 0; vert = 0;
    input_scan(); swiWaitForVBlank(); input_scan();
    cam_on = 1; hide_rider = 1; scene = 4; setBrightness(3, 0);
    for (int t = 0; t < EN_SHOT; t++) {
        float ft = (float)t; scene_t = ft;
        float bz = en_bz(ft);
        if (t < 128) { float k = ft / 128; cam_p[0] = cs_lerp(-4.6f, -3.8f, k); cam_p[1] = 1.55f; cam_p[2] = 5.2f; cam_t[0] = 0.5f; cam_t[1] = 1.3f; cam_t[2] = 4.4f; }
        else if (t < (int)EN_FIRE) { float k = cs_ease((ft - 128) / 42); cam_p[0] = cs_lerp(-3.8f, -2.7f, k); cam_p[1] = 1.5f; cam_p[2] = cs_lerp(4.4f, 4.1f, k); cam_t[0] = 0; cam_t[1] = 1.35f; cam_t[2] = cs_lerp(4.4f, 3.0f, k); }
        else if (t < (int)EN_CART - 40) { float zc = bz + 1.4f; if (zc < 3.2f) zc = 3.2f; cam_p[0] = -1.9f; cam_p[1] = 1.42f; cam_p[2] = zc; cam_t[0] = EN_BX; cam_t[1] = 1.35f; cam_t[2] = bz - 0.2f; }
        else if (t < (int)EN_HIT) { float k = cs_ease((ft - (EN_CART - 40)) / 76); cam_p[0] = cs_lerp(-1.9f, -1.0f, k); cam_p[1] = 1.4f; cam_p[2] = cs_lerp(3.2f, 2.7f, k); cam_t[0] = EN_BX; cam_t[1] = 1.35f; cam_t[2] = cs_lerp(bz - 0.2f, 2.05f, k); }
        else { float k = cs_ease((ft - EN_HIT) / 120); cam_p[0] = cs_lerp(-1.0f, -3.4f, k); cam_p[1] = cs_lerp(1.4f, 1.55f, k); cam_p[2] = cs_lerp(2.7f, 3.9f, k); cam_t[0] = cs_lerp(EN_BX, 0, k); cam_t[1] = cs_lerp(1.35f, 1.2f, k); cam_t[2] = cs_lerp(2.05f, 2.2f, k); }
        if (t == 100) sfx_noise(300, 90);                                  /* tyres */
        if (t == (int)EN_FIRE) { sfx_noise(900, 120); sfx_noise(500, 200); sfx_blip(110, 400); }
        if (t == (int)EN_CART) { sfx_noise(200, 140); sfx_blip(150, 300); }
        if (t == (int)EN_HIT) { sfx_noise(150, 200); sfx_blip(70, 500); }
        sfx_loop(0, 0, 0);
        skate_draw();
        if ((t & 15) == 0) cs_black();
        swiWaitForVBlank(); frame++;
        if (t >= (int)EN_FIRE && t < (int)EN_FIRE + 3) setBrightness(3, 12); else if (t >= (int)EN_HIT && t < (int)EN_HIT + 3) setBrightness(3, 10); else setBrightness(3, 0);
    }
    /* ---- the flashback: pork store sandwich, the ducks, the girls at the Bada Bing - all black and white */
    setBrightness(3, 0); g_bw = 1; set_sk_look(); scenes_built = 0; scenes_build();
    for (int t = 0; t < EN_FLASH * 3; t++) {
        int sh = t / EN_FLASH, u = t % EN_FLASH; float ut = (float)u;
        hide_rider = 1; cam_on = 1;
        if (sh == 0) { scene = 3; scene_t = 30.0f + ut; cam_t[0] = -0.4f + 0.3f * ut / 84; cam_t[1] = 2.1f; cam_t[2] = 0; cam_p[0] = cam_t[0] + 0.6f; cam_p[1] = 1.5f; cam_p[2] = 8.4f - 0.02f * ut; }
        else if (sh == 1) {
            scene = 1; scene_t = 60.0f + ut; hide_rider = 0; sx = -3.0f + ut * 0.1f; sz = -0.15f; sy = 0.12f; yaw = 90; yawvis = 90; spd = 0.12f; air = 0; grind = 0; gtype = 0; gbal = 0.3f * sinf(ut * 0.2f); bail_t = 0;
            cam_t[0] = 0.42f * sx; cam_t[1] = 0.9f; cam_t[2] = 0; cam_p[0] = cam_t[0] + 0.8f; cam_p[1] = 1.9f; cam_p[2] = 6.4f;
        } else { scene = 2; scene_t = 200.0f + ut; cam_t[0] = 6.6f; cam_t[1] = 1.3f; cam_t[2] = -4.3f; cam_p[0] = 6.4f + 1.0f * ut / 84; cam_p[1] = 1.7f; cam_p[2] = 2.6f; }
        skate_draw();
        if ((t & 15) == 0) cs_black();
        swiWaitForVBlank(); frame++;
        int fi = u < 8 ? 8 - u : u > EN_FLASH - 8 ? u - (EN_FLASH - 8) : 0; setBrightness(3, -fi * 2);       /* quick dip to black between the memories */
    }
    /* ---- black for three seconds, then THE END */
    scene = 4; scene_t = 0; setBrightness(3, -16); cs_black();
    for (int t = 0; t < 180; t++) { swiWaitForVBlank(); frame++; }
    g_bw = 2; scene = 0; hide_rider = 1;
    setBrightness(3, 0);
    for (int t = 0; t < 260; t++) {
        glClearColor(0, 0, 0, 31);
        glMatrixMode(GL_MODELVIEW); glLoadIdentity(); gluLookAt(0, 0, 7.0f * SC, 0, 0, 0, 0, 1, 0);
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(20)); glBindTexture(0, 0);
        glPushMatrix(); glRotateY(8 * sinf(t * 0.03f));
        static const char TE[7] = { 'T', 'H', 'E', ' ', 'E', 'N', 'D' };
        for (int i = 0; i < 7; i++) if (TE[i] != ' ') { glPushMatrix(); glTranslatef((i - 3) * 0.85f * SC, 0, 0); letter3d(TE[i], 0.15f); glPopMatrix(1); }
        glPopMatrix(1);
        glFlush(0); swiWaitForVBlank(); frame++;
        input_scan(); if (t > 100 && (keys_down() & (KEY_A | KEY_B | KEY_START))) break;
    }
    g_bw = 0; ending_on = 0; scene = 0; cam_on = 0; hide_rider = 0; setBrightness(3, 0);
    scenes_built = 0; sfx_stop_loop();
}
static int title_skip;                      /* 1: back to the title menu; 2: back to the save-slot picker */
static void title_screen(void)
{
    int ph = title_skip == 2 ? 2 : (title_skip ? 1 : 0);
    menu_sel = ph == 1 ? 1 : 0; int shown = -1;
    title_phase = ph; if (title_skip) { mus_play(1); title_skip = 0; }
    if (title_phase == 2) { menuSlot = activeSlot; slotMsg[0] = 0; slotMsgT = 0; eraseArm = -1; }
    scenes_build(); scene = 3; cam_on = 1; hide_rider = 1;
    for (;;) {
        title_attract(&shown);                                     /* the park behind the menu, on the top screen */
        input_scan(); u32 kd = keys_down();
        if (title_phase == 2) {
            if (slotMsgT > 0) slotMsgT--;
            if (kd & KEY_UP) { menuSlot = (menuSlot + SV_SLOTS - 1) % SV_SLOTS; eraseArm = -1; slotMsgT = 0; }
            if (kd & KEY_DOWN) { menuSlot = (menuSlot + 1) % SV_SLOTS; eraseArm = -1; slotMsgT = 0; }
            if (kd & KEY_X) {
                if (slotInfo[menuSlot].valid) {
                    if (eraseArm == menuSlot) { sv_erase_slot(menuSlot); strcpy(slotMsg, "SLOT ERASED"); slotMsgT = 130; eraseArm = -1; }
                    else { eraseArm = menuSlot; strcpy(slotMsg, "PRESS X AGAIN TO ERASE"); slotMsgT = 140; }
                } else { strcpy(slotMsg, "SLOT IS ALREADY EMPTY"); slotMsgT = 100; }
            }
            if (kd & (KEY_A | KEY_START)) { sv_load_slot(menuSlot); title_phase = 1; mus_play(1); sfx_blip(660, 40); }
            if (kd & KEY_B) { title_phase = 0; }
            if (kd & KEY_TOUCH) {
                touchPosition tp; touch_get(&tp);
                for (int i = 0; i < SV_SLOTS; i++) {
                    int y = 86 + i * 28;
                    if (tp.px >= 16 && tp.px <= 240 && tp.py >= y && tp.py < y + 24) {
                        menuSlot = i; sv_load_slot(menuSlot); title_phase = 1; mus_play(1); sfx_blip(660, 40); break;
                    }
                }
            }
            scene = 3; hide_rider = 1; scene_t = (float)frame;
            cam_t[0] = -0.4f + 0.5f * sinf(frame * 0.007f); cam_t[1] = 2.1f; cam_t[2] = 0.0f; cam_p[0] = cam_t[0] + 0.6f; cam_p[1] = 1.5f; cam_p[2] = 8.4f;
            skate_draw(); title_paint(); swiWaitForVBlank(); frame++; continue;
        }
        if (title_phase == 1) {
            if (kd & KEY_UP) { menu_sel = (menu_sel + 5) % 6; if (menu_sel == 2 && !CAMP_N) menu_sel = 1; }
            if (kd & KEY_DOWN) { menu_sel = (menu_sel + 1) % 6; if (menu_sel == 2 && !CAMP_N) menu_sel = 3; }
        }
        if (!title_phase) {
            if (kd & (KEY_A | KEY_START)) { title_phase = 2; menuSlot = activeSlot; eraseArm = -1; slotMsgT = 0; mus_play(1); sfx_blip(660, 40); }
            scene = 3; hide_rider = 1; scene_t = (float)frame;
            cam_t[0] = -0.4f + 0.5f * sinf(frame * 0.007f); cam_t[1] = 2.1f; cam_t[2] = 0.0f; cam_p[0] = cam_t[0] + 0.6f; cam_p[1] = 1.5f; cam_p[2] = 8.4f;
            skate_draw(); title_paint(); swiWaitForVBlank(); frame++; continue;
        }
        if (menu_sel == 1 && CAMP_N) {
            int n = levels_open();                                    /* the mall stays shut until all four levels are clean */
            if (CAMP_I >= n) CAMP_I = 0;
            if (kd & KEY_LEFT) CAMP_I = (CAMP_I + n - 1) % n;
            if (kd & KEY_RIGHT) CAMP_I = (CAMP_I + 1) % n;
            if (kd & (KEY_LEFT | KEY_RIGHT)) sfx_blip(660, 30);
        }
        if (menu_sel == 2 && CAMP_N && (kd & (KEY_LEFT | KEY_RIGHT))) {
            int u = sk_unlocked();
            if (u > 1) { skater_sel = (skater_sel + ((kd & KEY_RIGHT) ? 1 : u - 1)) % u; look_dirty = 1; sfx_blip(880, 30); }
            else sfx_blip(220, 40);                                   /* Tony only: the pad buzzes, nothing changes */
        }
        if ((kd & KEY_A) || (kd & KEY_START)) {
            if (menu_sel == 4) { stats_screen(); continue; }
            if (menu_sel == 5) { for (;;) { credits_paint(); swiWaitForVBlank(); input_scan(); if (keys_down() & (KEY_A | KEY_B | KEY_START)) break; } menu_sel = 0; continue; }
            free_mode = menu_sel == 3; scene = 0; cam_on = 0; hide_rider = 0; return;
        }
        if (kd & KEY_B) { free_mode = 0; scene = 0; cam_on = 0; hide_rider = 0; return; }
        scene_t = (float)frame;                                     /* Tony outside Satriale's, camera drifting slowly */
        cam_t[0] = -0.4f + 0.5f * sinf(frame * 0.007f); cam_t[1] = 2.1f; cam_t[2] = 0.0f;
        cam_p[0] = cam_t[0] + 0.6f; cam_p[1] = 1.5f; cam_p[2] = 8.4f;
        skate_draw();
        title_paint(); swiWaitForVBlank(); frame++;
    }
}

void skate_boot(u16 *subfb) { fb = subfb; load_cfg(); load_coach(); load_campaign(); CAMP_I = 0; skate_save_open(); sv_scan(); sv_load_slot(activeSlot); mus_play(0);
#ifdef SK_TEST_LVL
    CAMP_I = SK_TEST_LVL; if (CAMP_I < 0) CAMP_I = 0; if (CAMP_I >= CAMP_N) CAMP_I = CAMP_N - 1;
    for (;;) skate_game();
#endif
#ifdef SK_UNLOCK_TEST
    sk_done = (SK_UNLOCK_TEST == 1 ? 0x1Fu : SK_UNLOCK_TEST == 2 ? 0x0Fu : 0x07u) << 5; lv_full = 15; gb_full = 3; skater_sel = 2; CAMP_I = SK_UNLOCK_TEST == 1 ? 6 : 4;
    if (SK_UNLOCK_TEST == 1) { title_skip = 1; title_screen(); for (;;) swiWaitForVBlank(); }
    for (;;) skate_game();
#endif
#ifdef CS_TEST
    CAMP_N = 4; CAMP_I = (CS_TEST) - 1; if (CAMP_I < 0) CAMP_I = 0; if (CAMP_I > 3) CAMP_I = 3;
    for (;;) level_cutscene(CAMP_I);
#endif
#ifdef SK_QUICK
    CF.park = 0; CAMP_N = 0; for (;;) skate_game();
#endif
    cutscene(); title_skip = 0; for (;;) { title_screen(); for (;;) { if (CAMP_N && !free_mode) level_cutscene(CAMP_I); int quit = skate_game(); glClearColor(3, 3, 5, 31); if (free_mode) { title_skip = 1; break; } if (quit == 2) { title_skip = 2; break; } if (ending_due()) { ending_seen = 1; ending_seen = 1; sv_save(); ending(); CAMP_I = 0; title_skip = 1; break; } if (CAMP_N && !quit) CAMP_I = (CAMP_I + 1) % levels_open(); } } }
