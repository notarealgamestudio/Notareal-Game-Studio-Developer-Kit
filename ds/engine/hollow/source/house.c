// Joe's house, and the game on his floor: JABRONI HAWK GO SKATER PRO.
// Trick rules follow the skating ROM notes in DESIGN.md 7b: ollies, flips, grabs, spins, grinds with a balance
// meter, combos that are lost on a bail, a special meter, a 2-minute run with High / Pro / SICK score goals.
#include "icw.h"
#include "../../../shared/skate_tricks.h"
#include "motion.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "font_ui_bin.h"
#include "font_big_bin.h"

static u16 *fb;

// ================================================================ the skate game
// ================================================================ the skate game
// Park: quarter pipes with coping, a kicker, rails, bench ledges, a dumpster gap. Tricks follow the skating notes in DESIGN.md 7b:
// ollie / flip tricks / grabs / spins in the air, rail + ledge + coping grinds with a balance meter, manuals, combos that bank on a clean
// landing and are lost on a bail, special meter, 2 minute run. The skater's legs are solved so both feet stay on the deck (no hovering).
typedef struct { float x0, z0, x1, z1, h; int kind; } Rail;       // kind 0 rail, 1 ledge, 2 coping
#define NRAIL 7
/* The two coping grinds used to run from x -18 to 18, and the mural walls stand at x +/-18: you could grind off the
 * end and end up inside the paintings, where the boundary check refused every move for the rest of the run. They now
 * stop at the coping's own corner, x +/-17.1, so the grind always ends on the deck. */
#define PARK_X 17.1f
static const Rail RAILS[NRAIL] = { { -12, -6, -2, -6, 0.7f, 0 }, { 4, 6, 14, 6, 0.7f, 0 }, { -15, 2, -15, 10, 0.9f, 0 },
                                   { -7, 7.85f, -5, 7.85f, 0.5f, 1 }, { 5, 7.85f, 7, 7.85f, 0.5f, 1 },
                                   { -PARK_X, -14, PARK_X, -14, 2.25f, 2 }, { -PARK_X, 14, PARK_X, 14, 2.25f, 2 } };
/* The warehouse (Joe's story unlock): a real Tony Hawk style indoor level, bigger than Joe's floor, with the
 * ICW ring standing in the middle of the floor. The ring is a low funbox you can roll up, and its apron and
 * ropes are grind lines. */
#define BIG_X 26.0f
#define BIG_Z 20.0f
#define NRB 14
static const Rail RAILS_BIG[NRB] = {
    { -5.5f, -4.5f, 5.5f, -4.5f, 0.62f, 1 }, { -5.5f, 4.5f, 5.5f, 4.5f, 0.62f, 1 },        // ring apron, four sides
    { -5.5f, -4.5f, -5.5f, 4.5f, 0.62f, 1 }, { 5.5f, -4.5f, 5.5f, 4.5f, 0.62f, 1 },
    { -4.4f, -3.4f, 4.4f, -3.4f, 1.05f, 0 }, { -4.4f, 3.4f, 4.4f, 3.4f, 1.05f, 0 },        // the ropes
    { -4.4f, -3.4f, -4.4f, 3.4f, 1.05f, 0 }, { 4.4f, -3.4f, 4.4f, 3.4f, 1.05f, 0 },
    { -24, -12, -14, -12, 0.8f, 0 }, { 14, -12, 24, -12, 0.8f, 0 },                        // warehouse rails
    { -24, 8, -18, 8, 0.8f, 0 }, { 18, 8, 24, 8, 0.8f, 0 },
    /* the two quarter pipes had no grind line on their lips at all, so the coping could not be ground in this
     * level: the board came down the wall and the run went on. Every vert wall has a coping line now. */
    { -BIG_X, -BIG_Z, BIG_X, -BIG_Z, 2.25f, 2 }, { -BIG_X, BIG_Z, BIG_X, BIG_Z, 2.25f, 2 },
};
static int big;                                  // 0 Joe's floor park, 1 the warehouse
static float lim_x = PARK_X, cop_z = 14.0f;      // play area half width and coping distance of the level in play
static const Rail *rails = RAILS;
static int n_rails = NRAIL;
/* J-A-B-R-O-N-I. N and I used to sit 4.5 m up over the coping, which is above the highest vert air a full pump gives,
 * so the last two letters could not be collected. They now hang a little over each wall at a height a pumped air reaches. */
static const float LET[7][3] = { { -7, 1.6f, -6 }, { 0, 2.6f, 0 }, { 9, 1.6f, 6 }, { -15, 2.0f, 6 }, { 8, 2.4f, -5 }, { 0, 3.1f, 11.2f }, { 0, 3.1f, -11.2f } };
static const u32 *dl_park, *dl_wh;
#define DEG 57.2958f

// world state
static float sx, sz, sy, vy, yaw, yawvis, spd, camyaw, spin, pitch_s, roll_s;
static float spin_acc;      /* how fast the body turns this air, degrees a frame: it builds while the pad is held */
static char air_last[24];   /* the last flip or grab this air, so the spin can be named with it (540 KICKFLIP) */
static int air, vert, crouch, grab, grind = -1, gtype, gdir, bail_t, special_on, manual, over_dump, msg_t;
static int g_last = -1, g_left;   /* the rail just left, and how long it stays off-limits: a held X must not re-lock in the same spot */
static float gbal, gvel, gpos, mbal, mvel, grind_mult;
static int ln_air, bank_t;       /* the combo stays open for a moment after a grind or a manual, the way THPS links tricks */
/* The owner's layout, the same one the Tony Soprano DS skater uses: the flip, the grab, the grind and the lip trick
 * come from one direction table, manuals and flatland sit on d-pad taps, the specials on two directions then a button,
 * and only the nollie and the revert stay on the two shoulder buttons. */
static int flip_n, flip_t, man_tap, man_tap_t, man_btn, man_btn_t, up2_t, seq_a, seq_b, seq_t, gtap_t;
static int atap_t, flat_t, flat_id, manual_t, grind_t, hold_done, endless_done, bank_tap_t, touch_cd, wall_done;   /* timers for the move book rows */
static float body_ang; static int body_t, body_dir;                                             /* a body flip: backflip and front flip */
static float ped_x, ped_z; static int ped_down_t, ped_near;                                    /* the pedestrian in the park */
static int dirn(int dx, int dy)
{
    if (dx && dy) return dx > 0 ? (dy > 0 ? 6 : 8) : (dy > 0 ? 5 : 7);
    if (dy) return dy > 0 ? 1 : 2;
    if (dx) return dx > 0 ? 4 : 3;
    return 0;
}
static int rev_t, slide_t;       /* revert window after a landing, and the powerslide hold */
static int stall_t, hp_done;     /* a lip trick is a stall: how long it has been held, and its handplant */
static int still_t;              /* frames after a lip drop-in where the coping must not grab the board again */
#define LIP_BASE 20
#define IS_LIP(t)  ((t) >= LIP_BASE && (t) < LIP_BASE + 8)   /* a lip trick is a pose on the coping: 20 + the row in the lip list */
#define IS_RAIL(t) ((t) >= 0 && !IS_LIP(t))
static float vz_air;             /* drift of a vert air: out over the coping, then pulled back into the ramp */
static int vturn_done;           /* the apex has been turned round, so the wall is now below the skater */
// board animation: target / current rotation about x (impossible), y (shove-it), z (flip)
static float bt[3], bc[3], board_lift, board_pitch_extra, push_t;
static float bx_w, by_w, bz_w, bvx, bvy, bvz, bspin;                  // the board on its own after a bail
static int score, combo_pts, combo_n, special, timer, letters, did_dumpster, trick_n, flip_comp[3], grab_t, air_t;
static char combo_str[64], msg[40];
static const Look *skater;
// smoothed pose scalars
static float s_ph = 0.85f, s_hipB = 20, s_hipF = 30, s_spread = 10;
static Motion sk_m;

/* ---- pick-ups: three packs of Marlboro Reds and three Monster Energy cans, spread round the park ----
 * These replace the gabagool the sketch had: cigarettes and energy drinks, which is what a 2 minute run in this park is
 * made of. i < 3 is a cigarette pack, i >= 3 a can. */
#define NPCK 6
static float PKC[NPCK][3]; static unsigned pk_got; static int pk_n, pk_count;
static void pk_place(void)
{
    static const float P[NPCK][3] = { { -9.0f, 1.0f, -6.4f }, { 7.6f, 1.0f, 6.6f }, { -15.2f, 1.2f, 5.4f },
                                      { 3.0f, 1.1f, 10.6f }, { -4.0f, 1.1f, -11.2f }, { 12.0f, 1.1f, -8.6f } };
    for (int i = 0; i < NPCK; i++) for (int k = 0; k < 3; k++) PKC[i][k] = P[i][k];
    pk_n = NPCK; pk_got = 0; pk_count = 0;
}
static void pk_draw(void)
{
    if (!pk_n) return;
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(8)); glBindTexture(0, 0);
    for (int i = 0; i < pk_n; i++) if (!((pk_got >> i) & 1)) {
        glPushMatrix();
        glTranslatef(PKC[i][0] * SC, (PKC[i][1] + sinf(frame * 0.08f + i) * 0.1f) * SC, PKC[i][2] * SC);
        glRotateY(frame * 2 + i * 55);
        if (i < 3) {                          /* a pack of Marlboro Reds: white box, red lid, red chevron on the front */
            box(-0.09f, -0.13f, -0.05f, 0.09f, 0.13f, 0.05f, 242, 240, 236);
            box(-0.091f, 0.05f, -0.051f, 0.091f, 0.13f, 0.051f, 198, 30, 34);
            box(-0.04f, -0.03f, -0.052f, 0.04f, 0.01f, 0.052f, 198, 30, 34);
        } else {                              /* a Monster Energy can: black body, green claw mark, silver top */
            box(-0.07f, -0.14f, -0.07f, 0.07f, 0.14f, 0.07f, 24, 26, 24);
            box(-0.071f, -0.05f, -0.045f, 0.071f, 0.05f, 0.045f, 62, 222, 92);
            box(-0.06f, 0.14f, -0.06f, 0.06f, 0.165f, 0.06f, 196, 200, 206);
        }
        glPopMatrix(1);
    }
}
static float surf(float x, float z, float *gx, float *gz)          // ground height under (x, z) and its slope
{
    float az = fabsf(z), sgn = z < 0 ? -1.0f : 1.0f; *gx = 0; *gz = 0;
    if (big) {
        /* The ICW ring: a 0.6 m mat with a one-metre ramp on every side, so a rider can roll up it as
         * well as ollie onto it. Its apron rails sit just above the mat. */
        if (fabsf(x) < 6.5f && az < 5.5f) {
            float hx = fabsf(x), hz = az, h = 0.6f;
            if (hx > 5.5f) { float u = 6.5f - hx; if (u < h) h = u; *gx = (x < 0 ? 1.0f : -1.0f) * 0.55f; }
            if (hz > 4.5f) { float u = 5.5f - hz; if (u < h) h = u; *gz = (z < 0 ? 1.0f : -1.0f) * 0.55f; }
            return h;
        }
    }
    if (az >= cop_z - 2 && az < cop_z) { float u = (az - (cop_z - 2)) * 0.5f; if (u > 0.985f) u = 0.985f; float r = sqrtf(1 - u * u); *gz = sgn * 1.1f * u / r; return 2.2f * (1 - r); }
    if (az >= cop_z) return 2.2f;
    if (!big && x > 7.0f && x < 9.0f && z > -5.6f && z < -4.4f) return 1.2f;      /* land on the dumpster instead of falling into it */
    if (!big && fabsf(x) < 2.0f && az < 1.4f) { *gz = (z < 0 ? 1.0f : -1.0f) * 0.5f; return 0.7f * (1 - az / 1.4f); }
    return 0;
}

static void add_trick(const char *name, int pts)
{
    sfx(SFX_TRICK);
    combo_pts += pts; combo_n++;
    if (strlen(combo_str) + strlen(name) + 4 < sizeof combo_str) { if (combo_str[0]) strcat(combo_str, " + "); strcat(combo_str, name); }
    else strcpy(combo_str, name);
}
static void say(const char *s) { strcpy(msg, s); msg_t = 120; }
static void bank(void)
{
    if (!combo_n) return;
    int total = combo_pts * combo_n;
    score += total; special += total / 40; if (special > 100) special = 100;
    char b[48]; sprintf(b, "%d x %d = %d", combo_pts, combo_n, total); say(b);
    combo_pts = combo_n = 0; combo_str[0] = 0;
}
static void board_reset(void) { for (int i = 0; i < 3; i++) bt[i] = bc[i] = 0; flip_comp[0] = flip_comp[1] = flip_comp[2] = 0; board_lift = 0; board_pitch_extra = 0; flip_n = 0; flip_t = 0; }
// The murals are the edge of the world. This runs in every state (ground, air, grind, bail) and always pulls the
// skater back inside, so no single move can leave them stuck in a wall for the rest of the run.
static void park_bounds(void)
{
    if (sx > lim_x) sx = lim_x; else if (sx < -lim_x) sx = -lim_x;
    if (sy > 1.9f) { float dz = cop_z + 1.6f; if (sz > dz) sz = dz; else if (sz < -dz) sz = -dz; }
    if (grind >= 0 && (sx > lim_x - 0.05f || sx < -lim_x + 0.05f)) {
        /* A coping grind that runs off the end of the lip drops into the ramp and rides away, the way a THPS grind
         * off the end of the coping leaves you in the flat. Before this the skater sat on the deck at the wall and
         * launched and landed in place: the combo climbed for as long as he stayed there. */
        float sg = sz < 0 ? -1.0f : 1.0f;
        grind = -1; air = 1; air_t = 0; vert = 0; vturn_done = 0; spin = 0; still_t = 20;
        yaw = sg > 0 ? 180.0f : 0.0f; yawvis = yaw; sz = sg * (cop_z - 0.1f); vy = 0.03f;
        if (spd < 0.09f) spd = 0.09f;
    }
}
static void bail(void)
{
    sfx(SFX_BAIL); bail_t = 75; combo_pts = combo_n = 0; combo_str[0] = 0; grind = -1; grab = 0; manual = 0; air = 0; vert = 0;
    bx_w = sx; by_w = sy + 0.1f; bz_w = sz; bvx = sinf(yaw / DEG) * spd * 1.3f; bvz = cosf(yaw / DEG) * spd * 1.3f; bvy = 0.12f; bspin = 14;
    vy = 0; special = special * 2 / 3; say("BAIL!"); sk_m.init = 0; ln_air = 0; bank_t = 0;
}
static void build_park(void)
{
    rec_begin();
    poly(31, 0);
    BIND(0);
    BEGIN(GL_QUADS);
    /* Sky, tree line and grass. A DS vertex is fixed 1.12 scaled by SC (1/4), so a coordinate past 32 m wraps
     * round and comes back inside the park: the old sky sat at 60 m and the skyline at 58 m, which put giant
     * flat blue and grey slabs over the plaza (the owner's "giant walls everywhere"). Everything here stays
     * inside +/-30 m, and the horizon is a tree line, not buildings. */
    {
        const float E = 30.0f;
        for (int k = 0; k < 4; k++) {                                          // sky: 10 bands, pale horizon to deep blue
            float ax = k == 0 ? -E : k == 1 ? E : k == 2 ? E : -E, az = k == 0 ? -E : k == 1 ? -E : k == 2 ? E : E;
            float bx = k == 0 ? E : k == 1 ? E : k == 2 ? -E : -E, bz = k == 0 ? -E : k == 1 ? E : k == 2 ? E : -E;
            for (int b = 0; b < 10; b++) {
                float y0 = -1 + b * 3.0f, y1 = y0 + 3.0f, t0 = b / 10.0f, t1 = (b + 1) / 10.0f;
                C(198 - (int)(160 * t0), 220 - (int)(130 * t0), 247 - (int)(78 * t0)); V(ax, y0, az); V(bx, y0, bz);
                C(198 - (int)(160 * t1), 220 - (int)(130 * t1), 247 - (int)(78 * t1)); V(bx, y1, bz); V(ax, y1, az);
            }
        }
        for (int s = 0; s < 4; s++) {                                          // tree line just inside the sky
            for (int i = 0; i < 10; i++) {
                float a = -30 + i * 6.0f, b2 = a + 5.2f, h = 3.6f + ((i * 13 + s * 7) % 5) * 0.7f;
                float n = 29.2f, t = ((i * 5 + s * 3) % 3) * 0.25f;               // three green tones, so it does not read as a wall
                int r = (int)(34 + 18 * t), g = (int)(78 + 30 * t), bl = (int)(44 + 16 * t);
                if (s == 0) { C(r, g, bl); V(a, 0, -n); V(b2, 0, -n); V(b2, 1.8f, -n); V(a, 1.8f, -n);
                              C(r + 10, g + 16, bl + 8); V(a + 0.4f, 1.6f, -n); V(b2 - 0.3f, 1.6f, -n); V(b2 - 1.2f, h, -n); V(a + 1.0f, h - 0.4f, -n); }
                else if (s == 1) { C(r, g, bl); V(a, 0, n); V(b2, 0, n); V(b2, 1.8f, n); V(a, 1.8f, n);
                              C(r + 10, g + 16, bl + 8); V(a + 0.4f, 1.6f, n); V(b2 - 0.3f, 1.6f, n); V(b2 - 1.2f, h, n); V(a + 1.0f, h - 0.4f, n); }
                else if (s == 2) { C(r, g, bl); V(-n, 0, a); V(-n, 0, b2); V(-n, 1.8f, b2); V(-n, 1.8f, a);
                              C(r + 10, g + 16, bl + 8); V(-n, 1.6f, a + 0.4f); V(-n, 1.6f, b2 - 0.3f); V(-n, h, b2 - 1.2f); V(-n, h - 0.4f, a + 1.0f); }
                else { C(r, g, bl); V(n, 0, a); V(n, 0, b2); V(n, 1.8f, b2); V(n, 1.8f, a);
                              C(r + 10, g + 16, bl + 8); V(n, 1.6f, a + 0.4f); V(n, 1.6f, b2 - 0.3f); V(n, h, b2 - 1.2f); V(n, h - 0.4f, a + 1.0f); }
            }
        }
        C(96, 110, 80); V(-30, -0.02f, -30); V(30, -0.02f, -30); V(30, -0.02f, 30); V(-30, -0.02f, 30);   // grass beyond the park
    }
    // The floor: concrete slabs, each with its own tone, grout joints, oil stains and scuffs. The grout and the wear sit
    // a hair above the slabs so they never fight with them in the depth buffer.
    for (int j = -5; j < 5; j++) for (int i = -6; i < 6; i++) {
        float x0 = i * 3.0f, z0 = j * 2.8f;
        int h0 = (i * 7 + j * 13) & 7, h1 = (i * 11 + j * 5) & 7, h2 = (i * 5 + j * 3) & 3;
        C(154 + h0 * 2, 153 + h0 * 2, 154 + h0 * 2); V(x0, 0, z0);
        C(147 + h1 * 2, 146 + h1 * 2, 148 + h1 * 2); V(x0 + 3.0f, 0, z0);
        C(151 + h1, 150 + h1, 152 + h1); V(x0 + 3.0f, 0, z0 + 2.8f);
        C(142 + h2 * 2, 141 + h2 * 2, 144 + h2 * 2); V(x0, 0, z0 + 2.8f);
    }
    for (int i = -6; i <= 6; i++) {                        // grout: the joints between the slabs
        float x = i * 3.0f;
        C(94, 94, 99); V(x - 0.03f, 0.002f, -14); C(94, 94, 99); V(x + 0.03f, 0.002f, -14);
        C(106, 106, 111); V(x + 0.03f, 0.002f, 14); C(106, 106, 111); V(x - 0.03f, 0.002f, 14);
    }
    for (int j = -5; j <= 5; j++) {
        float z = j * 2.8f;
        C(94, 94, 99); V(-18, 0.002f, z - 0.03f); C(94, 94, 99); V(18, 0.002f, z - 0.03f);
        C(106, 106, 111); V(18, 0.002f, z + 0.03f); C(106, 106, 111); V(-18, 0.002f, z + 0.03f);
    }
    {   // stains and tyre scuffs: six dark patches, four thin streaks
        static const float ST[6][4] = { { -9, -4, -8.2f, -2.6f }, { 5.5f, 2.5f, 6.6f, 3.8f }, { 2, -9, 3.4f, -7.8f },
                                        { -13, 6, -12.2f, 7.2f }, { 8.5f, -10.5f, 9.6f, -9.4f }, { -3, 10, -2.2f, 11.2f } };
        for (int s = 0; s < 6; s++) {
            int g = 108 + ((s * 7) & 7);
            C(g, g, g + 3); V(ST[s][0], 0.004f, ST[s][1]); C(g, g, g + 3); V(ST[s][2], 0.004f, ST[s][1]);
            C(g, g, g + 3); V(ST[s][2], 0.004f, ST[s][3]); C(g, g, g + 3); V(ST[s][0], 0.004f, ST[s][3]);
        }
        static const float STREAK[4][4] = { { -14, -11, -6, -10.8f }, { 6, 8, 13, 8.2f }, { -2, -2, 4, -1.8f }, { -16, 3, -10, 3.2f } };
        for (int s = 0; s < 4; s++) {
            C(120, 120, 124); V(STREAK[s][0], 0.004f, STREAK[s][1]); C(120, 120, 124); V(STREAK[s][2], 0.004f, STREAK[s][1]);
            C(112, 112, 116); V(STREAK[s][2], 0.004f, STREAK[s][3]); C(112, 112, 116); V(STREAK[s][0], 0.004f, STREAK[s][3]);
        }
    }
    // curved quarter pipes with a deck behind them
    for (int s = -1; s <= 1; s += 2) {
        const int N = 6;
        for (int k = 0; k < N; k++) {
            float t0 = k / (float)N, t1 = (k + 1) / (float)N;
            float y0 = 2.2f * (1 - cosf(t0 * 1.5708f)), y1 = 2.2f * (1 - cosf(t1 * 1.5708f));
            float z0 = s * (12 + 2 * sinf(t0 * 1.5708f)), z1 = s * (12 + 2 * sinf(t1 * 1.5708f));
            int c0 = 120 + k * 14, c1 = 134 + k * 14;
            C(c0, c0 - 20, c0 - 52); V(-18, y0, z0); V(18, y0, z0); C(c1, c1 - 20, c1 - 52); V(18, y1, z1); V(-18, y1, z1);
        }
        C(110, 90, 60); V(-18, 2.2f, s * 14); V(18, 2.2f, s * 14); V(18, 2.2f, s * 16); V(-18, 2.2f, s * 16);          // deck
        C(80, 70, 50); V(-18, 0, s * 16); V(18, 0, s * 16); V(18, 2.2f, s * 16); V(-18, 2.2f, s * 16);
    }
    // kicker with a steel lip
    C(170, 140, 90); V(-2, 0, -1.4f); V(2, 0, -1.4f); C(210, 180, 120); V(2, 0.7f, 0); V(-2, 0.7f, 0);
    C(150, 120, 80); V(-2, 0, 1.4f); V(2, 0, 1.4f); C(210, 180, 120); V(2, 0.7f, 0); V(-2, 0.7f, 0);
    C(120, 96, 64); V(-2, 0, -1.4f); V(-2, 0, 1.4f); V(-2, 0.7f, 0); V(-2, 0.7f, 0);
    V(2, 0, -1.4f); V(2, 0, 1.4f); V(2, 0.7f, 0); V(2, 0.7f, 0);
    END();
    for (int s = -1; s <= 1; s += 2) {                                         // coping pipes and deck railings
        box(-18, 2.16f, s * 14 - 0.07f, 18, 2.3f, s * 14 + 0.07f, 200, 204, 214);
        for (int i = 0; i < 9; i++) box(-17.8f + i * 4.4f, 2.2f, s * 15.8f - 0.05f, -17.7f + i * 4.4f, 3.2f, s * 15.8f + 0.05f, 60, 60, 70);
        box(-18, 3.15f, s * 15.8f - 0.05f, 18, 3.25f, s * 15.8f + 0.05f, 220, 180, 40);
    }
    box(-2, 0.66f, -0.06f, 2, 0.72f, 0.06f, 200, 204, 214);
    for (int i = 0; i < 6; i++) box(-16 + i * 3.0f, 0.005f, -11.5f, -15.85f + i * 3.0f, 0.02f, -7.5f, 240, 240, 240);   // parking lines
    for (int i = -3; i < 3; i++) box(i * 6.0f - 0.02f, 0.004f, -10, i * 6.0f + 0.02f, 0.012f, 10, 110, 110, 116);       // expansion joints
    for (int i = 0; i < 3; i++) {                                              // rails: round-ish bars on posts
        const Rail *r = &RAILS[i];
        float t = 0.05f;
        if (r->z0 == r->z1) {
            box(r->x0, r->h - t, r->z0 - t, r->x1, r->h + t, r->z0 + t, 214, 218, 232);
            box(r->x0 - 0.02f, r->h + t - 0.02f, r->z0 - 0.02f, r->x1 + 0.02f, r->h + t, r->z0 + 0.02f, 255, 255, 255);
            for (float x = r->x0; x <= r->x1 + 0.01f; x += (r->x1 - r->x0) / 3) box(x - 0.04f, 0, r->z0 - 0.04f, x + 0.04f, r->h, r->z0 + 0.04f, 70, 74, 84);
        } else {
            box(r->x0 - t, r->h - t, r->z0, r->x0 + t, r->h + t, r->z1, 214, 218, 232);
            box(r->x0 - 0.02f, r->h + t - 0.02f, r->z0 - 0.02f, r->x0 + 0.02f, r->h + t, r->z1 + 0.02f, 255, 255, 255);
            for (float z = r->z0; z <= r->z1 + 0.01f; z += (r->z1 - r->z0) / 3) box(r->x0 - 0.04f, 0, z - 0.04f, r->x0 + 0.04f, r->h, z + 0.04f, 70, 74, 84);
        }
    }
    // the dumpster: green body, slanted lids, casters, a warning stripe
    box(7, 0.12f, -5.6f, 9, 1.2f, -4.4f, 36, 96, 58);
    box(6.95f, 1.0f, -5.65f, 9.05f, 1.06f, -4.35f, 26, 70, 44);
    box(7.05f, 1.2f, -5.55f, 7.98f, 1.32f, -4.45f, 30, 40, 36); box(8.02f, 1.2f, -5.55f, 8.95f, 1.32f, -4.45f, 30, 40, 36);
    box(7.2f, 0.5f, -4.41f, 8.8f, 0.62f, -4.38f, 240, 200, 40);
    for (int i = 0; i < 4; i++) box(7.1f + (i & 1) * 1.6f, 0, -5.5f + (i >> 1) * 0.9f, 7.3f + (i & 1) * 1.6f, 0.14f, -5.3f + (i >> 1) * 0.9f, 20, 20, 24);
    // No wall round the plaza: the grey side slabs, their painted murals and the blue wall behind the far deck are gone,
    // so the park looks out at the skyline and the grass beyond it (the owner asked for the blue and grey walls out).
    // The play area still ends at PARK_X; that is a rule, not a wall you can see.
    box(-5.6f, 2.2f, -16.15f, -5.3f, 5.8f, -16.05f, 60, 60, 70); box(5.3f, 2.2f, -16.15f, 5.6f, 5.8f, -16.05f, 60, 60, 70);
    box(-6, 2.6f, -16.1f, 6, 5.8f, -16.0f, 230, 60, 120); box(-5.6f, 2.9f, -16.0f, 5.6f, 5.5f, -15.95f, 255, 240, 200);   // JH billboard on two posts
    box(-18, 3.2f, 16.3f, 18, 6, 16.6f, 190, 150, 110);
    // lamp posts with glowing heads, planters with trees
    for (int i = 0; i < 4; i++) {
        float x = -15 + i * 9.0f;
        box(x, 0, -10.2f, x + 0.16f, 4, -10.04f, 60, 62, 70);
        box(x - 0.5f, 4, -10.4f, x + 0.6f, 4.12f, -9.9f, 60, 62, 70);
        box(x - 0.4f, 3.92f, -10.32f, x + 0.5f, 4.0f, -9.98f, 255, 244, 190);
    }
    for (int i = 0; i < 3; i++) {
        float x = -12 + i * 12.0f, z = 9.5f;
        box(x - 0.8f, 0, z - 0.8f, x + 0.8f, 0.5f, z + 0.8f, 130, 130, 140);
        box(x - 0.7f, 0.5f, z - 0.7f, x + 0.7f, 0.54f, z + 0.7f, 90, 70, 40);
        box(x - 0.1f, 0.5f, z - 0.1f, x + 0.1f, 2.2f, z + 0.1f, 100, 70, 40);
        box(x - 0.9f, 2.0f, z - 0.9f, x + 0.9f, 3.0f, z + 0.9f, 50, 140, 60);
        box(x - 0.6f, 2.9f, z - 0.6f, x + 0.6f, 3.5f, z + 0.6f, 70, 170, 80);
    }
    for (int i = 0; i < 2; i++) {                                              // benches
        float x = -6 + i * 12.0f;
        box(x - 1, 0.42f, 7.6f, x + 1, 0.5f, 8.1f, 150, 100, 60);
        box(x - 0.9f, 0, 7.7f, x - 0.8f, 0.42f, 8.0f, 60, 60, 66); box(x + 0.8f, 0, 7.7f, x + 0.9f, 0.42f, 8.0f, 60, 60, 66);
    }
    dl_park = rec_end();
}

/* The warehouse: a THPS-style indoor level, about twice the floor of Joe's park, with the ICW ring in the
 * middle. Its own pool keeps it apart from the arena and the park display lists. */
static u32 whpool[38000];   // 8 KB less: the intro needs the room, and the warehouse list fits
static void build_warehouse(void)
{
    rec_pool(whpool, REC_WORDS(whpool));
    rec_begin();
    poly(31, 0);
    BIND(0);
    BEGIN(GL_QUADS);
    /* floor: worn concrete slabs */
    for (int j = -7; j < 7; j++) for (int i = -9; i < 9; i++) {
        float x0 = i * 3.0f, z0 = j * 3.0f;
        int h0 = (i * 7 + j * 13) & 7, h1 = (i * 11 + j * 5) & 7;
        C(138 + h0 * 2, 136 + h0 * 2, 134 + h0 * 2); V(x0, 0, z0);
        C(130 + h1 * 2, 128 + h1 * 2, 126 + h1 * 2); V(x0 + 3.0f, 0, z0);
        C(134 + h1, 132 + h1, 130 + h1); V(x0 + 3.0f, 0, z0 + 3.0f);
        C(126 + h0, 124 + h0, 122 + h0); V(x0, 0, z0 + 3.0f);
    }
    /* painted lane round the ring, so the middle of the floor reads as the arena */
    C(58, 66, 96); V(-9, 0.01f, -8); V(9, 0.01f, -8); V(9, 0.01f, -6.6f); V(-9, 0.01f, -6.6f);
    C(58, 66, 96); V(-9, 0.01f, 6.6f); V(9, 0.01f, 6.6f); V(9, 0.01f, 8); V(-9, 0.01f, 8);
    C(58, 66, 96); V(-9, 0.01f, -8); V(-7.6f, 0.01f, -8); V(-7.6f, 0.01f, 8); V(-9, 0.01f, 8);
    C(58, 66, 96); V(7.6f, 0.01f, -8); V(9, 0.01f, -8); V(9, 0.01f, 8); V(7.6f, 0.01f, 8);
    /* the two quarter pipes, north and south, with a deck behind each */
    for (int s = -1; s <= 1; s += 2) {
        const int N = 7;
        for (int k = 0; k < N; k++) {
            float t0 = k / (float)N, t1 = (k + 1) / (float)N;
            float y0 = 2.2f * (1 - cosf(t0 * 1.5708f)), y1 = 2.2f * (1 - cosf(t1 * 1.5708f));
            float z0 = s * ((BIG_Z - 2) + 2 * sinf(t0 * 1.5708f)), z1 = s * ((BIG_Z - 2) + 2 * sinf(t1 * 1.5708f));
            int c0 = 104 + k * 12, c1 = 118 + k * 12;
            C(c0, c0 - 18, c0 - 48); V(-28, y0, z0); V(28, y0, z0); C(c1, c1 - 18, c1 - 48); V(28, y1, z1); V(-28, y1, z1);
        }
        C(96, 82, 58); V(-28, 2.2f, s * BIG_Z); V(28, 2.2f, s * BIG_Z); V(28, 2.2f, s * (BIG_Z + 2)); V(-28, 2.2f, s * (BIG_Z + 2));
        C(70, 62, 46); V(-28, 0, s * (BIG_Z + 2)); V(28, 0, s * (BIG_Z + 2)); V(28, 2.2f, s * (BIG_Z + 2)); V(-28, 2.2f, s * (BIG_Z + 2));
    }
    END();
    /* coping pipes and a safety rail along each deck */
    for (int s = -1; s <= 1; s += 2) {
        box(-28, 2.16f, s * BIG_Z - 0.07f, 28, 2.3f, s * BIG_Z + 0.07f, 200, 204, 214);
        box(-28, 3.1f, s * (BIG_Z + 1.8f) - 0.05f, 28, 3.2f, s * (BIG_Z + 1.8f) + 0.05f, 226, 186, 46);
        for (int i = 0; i < 15; i++) box(-27 + i * 3.9f, 2.2f, s * (BIG_Z + 1.8f) - 0.05f, -26.8f + i * 3.9f, 3.2f, s * (BIG_Z + 1.8f) + 0.05f, 58, 58, 68);
    }
    /* ---- the ICW ring, standing in the middle of the warehouse floor ---- */
    /* the apron ramps: a 1 m wedge on each side, the same band surf() turns into a slope */
    BEGIN(GL_QUADS);
    C(64, 74, 116);
    V(6.5f, 0, -4.5f); V(6.5f, 0, 4.5f); V(5.5f, 0.6f, 4.5f); V(5.5f, 0.6f, -4.5f);
    V(-6.5f, 0, 4.5f); V(-6.5f, 0, -4.5f); V(-5.5f, 0.6f, -4.5f); V(-5.5f, 0.6f, 4.5f);
    V(-5.5f, 0, 5.5f); V(5.5f, 0, 5.5f); V(5.5f, 0.6f, 4.5f); V(-5.5f, 0.6f, 4.5f);
    V(5.5f, 0, -5.5f); V(-5.5f, 0, -5.5f); V(-5.5f, 0.6f, -4.5f); V(5.5f, 0.6f, -4.5f);
    END();
    box(-6.5f, -0.02f, -5.5f, 6.5f, 0.30f, 5.5f, 28, 36, 72);                      // skirt under the ramps
    box(-5.5f, -0.02f, -4.5f, 5.5f, 0.6f, 4.5f, 34, 44, 86);                        // apron
    box(-6.6f, 0.55f, -5.6f, 6.6f, 0.66f, 5.6f, 68, 82, 140);                        // padded edge
    box(-4.5f, 0.6f, -3.5f, 4.5f, 0.64f, 3.5f, 26, 32, 62);                          // the mat
    box(-4.5f, 0.64f, -0.12f, 4.5f, 0.65f, 0.12f, 196, 46, 56);                      // centre stripe
    box(-4.0f, 0.66f, -3.0f, 4.0f, 0.67f, -2.6f, 236, 236, 230);                     // white mat border
    box(-4.0f, 0.66f, 2.6f, 4.0f, 0.67f, 3.0f, 236, 236, 230);
    box(-4.0f, 0.66f, -3.0f, -3.6f, 0.67f, 3.0f, 236, 236, 230);
    box(3.6f, 0.66f, -3.0f, 4.0f, 0.67f, 3.0f, 236, 236, 230);
    for (int i = 0; i < 4; i++) {                                                    // corner posts and turnbuckles
        float x = i & 1 ? 5.0f : -5.0f, z = i & 2 ? 4.0f : -4.0f;
        box(x - 0.09f, 0.6f, z - 0.09f, x + 0.09f, 2.0f, z + 0.09f, 176, 180, 192);
        box(x - 0.16f, 1.15f, z - 0.16f, x + 0.16f, 1.45f, z + 0.16f, i & 1 ? 190 : 40, i & 1 ? 60 : 80, i & 1 ? 60 : 180);
    }
    for (int s = -1; s <= 1; s += 2) {                                               // ropes: two per side
        box(-4.4f, 1.0f, s * 3.4f - 0.04f, 4.4f, 1.1f, s * 3.4f + 0.04f, 212, 56, 62);
        box(-4.4f, 1.38f, s * 3.4f - 0.04f, 4.4f, 1.48f, s * 3.4f + 0.04f, 232, 232, 228);
        box(s * 4.4f - 0.04f, 1.0f, -3.4f, s * 4.4f + 0.04f, 1.1f, 3.4f, 212, 56, 62);
        box(s * 4.4f - 0.04f, 1.38f, -3.4f, s * 4.4f + 0.04f, 1.48f, 3.4f, 232, 232, 228);
    }
    for (int i = 0; i < 3; i++) box(-3.0f + i * 2.4f, 0.18f, 5.5f, -1.6f + i * 2.4f, 0.5f, 5.62f, 240, 224, 190);      // the skirt, facing the floor
    box(-12, 1.9f, -23.2f, 12, 4.6f, -23.0f, 24, 26, 34);                                                            // ICW banner on the far wall
    box(-11, 2.4f, -22.95f, 11, 4.1f, -22.9f, 200, 60, 60);
    box(-9, 2.9f, -22.9f, 9, 3.6f, -22.88f, 240, 238, 230);
    /* warehouse dressing: roller doors, columns, crate stacks, a big fan */
    for (int i = -2; i <= 2; i++) box(i * 12 - 5, 0, 22.6f, i * 12 + 5, 6.2f, 23.0f, 120, 122, 130);
    for (int i = -2; i <= 2; i++) box(i * 12 - 5, 6.2f, 22.55f, i * 12 + 5, 6.6f, 23.0f, 70, 72, 82);
    for (int i = 0; i < 6; i++) { float x = -27 + i * 10.8f; box(x, 0, -23, x + 0.6f, 10, -22.4f, 86, 88, 96); box(x, 0, 22.4f, x + 0.6f, 10, 23, 86, 88, 96); }
    for (int i = 0; i < 5; i++) { float z = -18 + i * 9.0f; box(-29, 0, z, -28.4f, 10, z + 0.6f, 82, 84, 92); box(28.4f, 0, z, 29, 10, z + 0.6f, 82, 84, 92); }
    for (int c = 0; c < 3; c++) { float x = -25 + c * 22.0f, z = -17 + (c & 1) * 30.0f; box(x, 0, z, x + 1.4f, 1.0f, z + 1.4f, 150, 112, 70); box(x + 0.1f, 1.0f, z + 0.1f, x + 1.3f, 1.9f, z + 1.3f, 160, 120, 76); }
    box(-29, 6.6f, -23, 29, 6.9f, -22.6f, 40, 60, 70);                                                               // window strip
    box(-29, 9.6f, -23, 29, 10.0f, 23, 46, 48, 56);                                                                  // ceiling edge
    for (int i = 0; i < 4; i++) box(-20 + i * 13, 9.4f, -6, -12 + i * 13, 9.6f, 6, 250, 244, 210);                   // strip lights
    /* the merch table by the south wall, and the rail visuals */
    box(-3, 0, 18.4f, 3, 0.9f, 19.6f, 130, 96, 60); box(-2.6f, 0.9f, 18.6f, 2.6f, 1.05f, 19.4f, 210, 200, 180);
    for (int i = 0; i < 3; i++) box(-2.4f + i * 1.7f, 1.05f, 18.7f, -1.7f + i * 1.7f, 1.45f, 19.3f, 40 + i * 60, 70, 160 - i * 40);
    for (int i = 0; i < NRB; i++) {
        const Rail *r = &RAILS_BIG[i];
        float t = 0.05f;
        if (r->z0 == r->z1) {
            box(r->x0, r->h - t, r->z0 - t, r->x1, r->h + t, r->z0 + t, 214, 218, 232);
            for (float x = r->x0; x <= r->x1 + 0.01f; x += (r->x1 - r->x0) / 3) box(x - 0.04f, 0, r->z0 - 0.04f, x + 0.04f, r->h, r->z0 + 0.04f, 70, 74, 84);
        } else {
            box(r->x0 - t, r->h - t, r->z0, r->x0 + t, r->h + t, r->z1, 214, 218, 232);
            for (float z = r->z0; z <= r->z1 + 0.01f; z += (r->z1 - r->z0) / 3) box(r->x0 - 0.04f, 0, z - 0.04f, r->x0 + 0.04f, r->h, z + 0.04f, 70, 74, 84);
        }
    }
    dl_wh = rec_end();
    rec_pool(NULL, 0);
}
static void skate_hud(void)
{
    u16 *real = fb; fb = ui_back;
    for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(3, 2 + y / 48, 6 + y / 24));
    fill_rect(fb, 0, 0, 256, 22, RGB15(18, 6, 26)); fill_rect(fb, 0, 22, 256, 24, RGB15(8, 28, 12));
    draw_text_c(fb, font_big_bin, 128, 2, "JABRONI HAWK GO SKATER PRO", RGB15(31, 31, 31));
    char b[64];
    sprintf(b, "SCORE %d", score); draw_text(fb, font_big_bin, 8, 28, b, RGB15(31, 27, 8));
    sprintf(b, "%d:%02d", timer / 3600, (timer / 60) % 60); draw_text(fb, font_big_bin, 206, 28, b, timer < 600 ? RGB15(31, 10, 10) : RGB15(31, 31, 31));
    if (combo_n) { sprintf(b, "%d x %d", combo_pts, combo_n); draw_text(fb, font_big_bin, 8, 50, b, RGB15(12, 31, 14)); draw_text(fb, font_ui_bin, 8, 70, combo_str, RGB15(31, 31, 31)); }
    else if (msg_t) draw_text(fb, font_big_bin, 8, 50, msg, RGB15(31, 31, 31));
    draw_text(fb, font_ui_bin, 8, 90, "SPECIAL", RGB15(22, 22, 28));
    fill_rect(fb, 62, 92, 164, 100, RGB15(4, 4, 6)); fill_rect(fb, 63, 93, 63 + special, 99, special >= 100 ? RGB15(31, 26, 4) : RGB15(8, 16, 28));
    if (special >= 100) draw_text(fb, font_ui_bin, 166, 90, "2 DIRS + KEY!", RGB15(31, 26, 4));
    if (grind >= 0 || manual) {                                                // balance meter close-up
        float bb = grind >= 0 ? gbal : mbal;
        draw_text(fb, font_ui_bin, 8, 106, grind >= 0 ? "BALANCE" : "MANUAL", RGB15(22, 22, 28));
        fill_rect(fb, 62, 108, 164, 116, RGB15(4, 4, 6)); fill_rect(fb, 112, 106, 114, 118, RGB15(20, 20, 20));
        int bx = 113 + (int)(bb * 48); fill_rect(fb, bx - 3, 105, bx + 3, 119, fabsf(bb) > 0.7f ? RGB15(31, 8, 8) : RGB15(10, 31, 12));
    }
    static const char *L = "JABRONI";
    for (int i = 0; i < 7; i++) { char s[2] = { L[i], 0 }; draw_text(fb, font_big_bin, 10 + i * 18, 124, s, (letters >> i) & 1 ? RGB15(31, 27, 6) : RGB15(8, 8, 12)); }
    draw_text(fb, font_ui_bin, 146, 128, score >= 60000 ? "SICK SCORE!" : score >= 30000 ? "PRO SCORE" : score >= 10000 ? "HIGH SCORE" : "GOAL: 10,000", RGB15(24, 28, 31));
    if (big) draw_text(fb, font_ui_bin, 8, 142, "GOAL: GRIND THE RING ROPES", RGB15(31, 26, 8));
    else draw_text(fb, font_ui_bin, 8, 142, did_dumpster ? "GOAL DONE: KICKFLIP THE DUMPSTER" : "GOAL: KICKFLIP OVER THE DUMPSTER", did_dumpster ? RGB15(10, 31, 12) : RGB15(22, 22, 28));
    sprintf(b, "SMOKES/ENERGY %d/%d", pk_count, pk_n); draw_text(fb, font_ui_bin, 170, 106, b, RGB15(24, 28, 31));
    fill_rect(fb, 0, 156, 256, 192, RGB15(2, 2, 4)); fill_rect(fb, 0, 156, 256, 157, RGB15(8, 28, 12));
    draw_text(fb, font_ui_bin, 4, 159, "B OLLIE  Y+DIR FLIP  A+DIR GRAB", RGB15(20, 21, 27));
    draw_text(fb, font_ui_bin, 4, 171, "X+DIR GRIND/LIP  UP,DOWN MANUAL", RGB15(20, 21, 27));
    draw_text(fb, font_ui_bin, 4, 183, "LEFT/RIGHT SPIN  R REVERT  SELECT MOVES", RGB15(20, 21, 27));
    fb = real; ui_flip(fb);
}

// ---- grabs: which hand, board lift/pitch/yaw while held, arm reach, body height. The name and the points come
// from the shared move book (trick_nth(TT_GRAB, code)), so the book page and the game cannot disagree. `body` is the
// pelvis height as a fraction of the skater's full height: a grab is a reach, not a crouch, so each row carries its
// own body height. The 16 rows that had no look of their own copy the nearest one and change one thing.
typedef struct { int hand; float lift, pitch, byaw, sh, roll, torso, hipB, hipF, body; } Grab;
static const Grab GRABS[29] = {
    { 0, 0.26f, 6, 0, 100, 10, 38, 70, 80, 0.62f },     // INDY: trailing hand, toe edge between the feet
    { 1, 0.24f, 0, 12, 92, 30, 30, 85, 65, 0.68f },      // MELON: front hand, board rolled, knees forward
    { 1, 0.30f, 28, 0, 112, 6, 34, 60, 90, 0.66f },      // NOSE GRAB: front hand on the nose
    { 0, 0.30f, -28, 0, 112, 6, 34, 90, 60, 0.66f },     // TAIL GRAB: trailing hand on the tail
    { 0, 0.26f, 8, -14, 104, 28, 42, 72, 88, 0.64f },    // STALEFISH: trailing hand behind the rear truck
    { 1, 0.26f, 10, 0, 96, 20, 32, 78, 84, 0.68f },      // MUTE: front hand on the toe edge
    /* METHOD: tall body, back arched, legs swept back, front hand on the toe edge, board kicked out behind */
    { 0, 0.24f, 22, -14, 96, 8, -10, -24, -18, 0.86f },
    { 0, 0.32f, 20, 0, 80, 40, -10, 90, 100, 0.66f },    // JAPAN AIR: rear hand tucks under, board tweaked
    { 1, 0.28f, 0, 18, 88, 44, 10, 84, 84, 0.90f },      // CHRIST AIR: both arms out, body straight
    { 0, 0.30f, 14, -8, 88, 26, 34, 70, 92, 0.66f },     // BENIHANA: board out behind, front foot on the nose
    { 1, 0.30f, 20, 10, 90, 24, 36, 96, 60, 0.58f },     // CROSSBONE: legs crossed behind
    { 0, 0.30f, 34, 0, 92, 16, 30, 64, 92, 0.72f },      // ROCKET AIR: like METHOD with the nose higher
    { 1, 0.34f, -8, -20, 100, 34, 50, 88, 88, 0.50f },   // COFFIN: body low and flat over the deck
    { 1, 0.24f, 12, 6, 98, 18, 36, 74, 80, 0.60f },      // SEATBELT AIR: front hand between the legs
    { 0, 0.30f, 16, 14, 96, 42, 20, 60, 96, 0.70f },     // AIRWALK: legs off the board to the side
    { 0, 0.26f, -6, 16, 104, 14, 26, 96, 64, 0.62f },    // SACKTAP: rear hand low, knees apart
    { 1, 0.22f, 6, 0, 110, 10, 60, 110, 110, 0.48f },    // CANNONBALL: knees to the chest
    { 0, 0.28f, 4, -18, 86, 46, 32, 80, 96, 0.78f },     // MADONNA: front leg out, rear hand on the rail edge
    { 0, 0.30f, 26, -10, 84, 12, 26, 84, 104, 0.68f },   // JUDO: rear hand, board behind the back
    { 1, 0.28f, 14, -12, 94, 30, 44, 98, 58, 0.56f },    // WRAP AROUND: like CROSSBONE, tighter
    { 1, 0.32f, 18, 0, 108, 8, 24, 58, 100, 0.72f },     // OLLIE NORTH: front foot off the nose
    { 1, 0.26f, 24, 8, 100, 12, 30, 74, 86, 0.66f },     // FINGERFLIP: hand on the nose, board spun
    { 0, 0.30f, 12, 20, 92, 28, 40, 88, 64, 0.62f },     // 360 SAL FLIP: board across, hand on the edge
    { 1, 0.28f, 6, -8, 96, 22, 30, 82, 78, 0.66f },      // SOUL: front hand on the heel edge
    { 0, 0.26f, 10, -6, 98, 26, 36, 88, 72, 0.64f },     // ROAST BEEF: rear hand under, board tucked
    { 1, 0.24f, 30, 0, 104, 16, 28, 70, 92, 0.60f },     // STINKBUG: both knees out, front hand on the nose
    { 0, 0.28f, -14, 0, 102, 20, 34, 96, 60, 0.62f },    // TAILWHIP GRAB: rear hand on the tail
    { 1, 0.30f, 30, 0, 110, 6, 26, 62, 92, 0.70f },      // NOSEBONE: nose up, front hand on the nose
    { 1, 0.26f, -14, 0, 96, 18, 34, 76, 88, 0.66f },     // CRAIL: front hand on the tail edge
};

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

static void skate_draw(void)
{
    if (big) glClearColor(26, 24, 24, 31); else glClearColor(12, 18, 30, 31);
    float d = yaw - camyaw; while (d > 180) d -= 360; while (d < -180) d += 360;
    if (!air) camyaw += d * 0.06f;
    float fx = sinf(camyaw / DEG), fz = cosf(camyaw / DEG);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    /* A vert air used to keep the street camera: 3.2 m up, 5.5 m back, while the skater went 3 m over a 2.2 m
     * wall. The camera stayed under the coping, so the deck and the plywood filled the view and hid the trick.
     * Over the wall the camera now rises with the skater and pulls back a little, and it stays on the park side
     * because it is behind the run-up heading. */
    float camd = vert ? 6.4f : 5.5f;
    float ey = vert ? (sy * 0.85f + 3.6f) : (sy * 0.6f + 3.2f);
    float ty = vert ? (sy * 0.85f + 0.9f) : (sy * 0.7f + 1.0f);
    gluLookAt((sx - fx * camd) * SC, ey * SC, (sz - fz * camd) * SC, sx * SC, ty * SC, sz * SC, 0, 1, 0);
    glCallList(big && dl_wh ? dl_wh : dl_park);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(4)); glBindTexture(0, 0);
    for (int i = 0; i < 7; i++) if (!((letters >> i) & 1)) {
        float b = sinf(frame * 0.1f + i) * 0.15f;
        glPushMatrix(); glTranslatef(LET[i][0] * SC, (LET[i][1] + b) * SC, LET[i][2] * SC); glRotateY(frame * 4 + i * 50);
        box(-0.25f, -0.25f, -0.06f, 0.25f, 0.25f, 0.06f, 255, 220, 40);
        glPopMatrix(1);
    }
    lights_on();
    float h = skater->height;
    // ---- what the body is doing -> target style
    float ph = 0.86f * h, hipB = 22, hipF = 32, spr = 9, torso = 12, head = -4, sh0 = 20, sh1 = 25, ro0 = 48, ro1 = 44, el0 = 20, el1 = 20, bank = 0, twist = 0;
    float lift = 0, bpitch = 0, byaw = 0, brollx = 0; int cls = MC_RUN;
    float carve = 0;
    if (!air && !bail_t && grind < 0 && !manual) {
        carve = ((keys_held() & KEY_RIGHT) ? 1.0f : (keys_held() & KEY_LEFT) ? -1.0f : 0) * (spd > 0.03f ? 1 : 0);
        bank = -carve * 7; twist = carve * 14; ro0 += carve * 8; ro1 -= carve * 8;
        /* 1.6 push strokes a second at full speed; the old rate was about 7.7 a second, which read as a buzz rather than a push */
        push_t += 0.167f * (0.3f + spd * 4.7f); float pp = sinf(push_t);
        hipB += 18 * pp; hipF -= 11 * pp; ph += pp * 0.030f * h; torso += pp * 4; ro0 += pp * 20; ro1 -= pp * 20;
    }
    if (crouch) { ph = 0.60f * h; hipB = 62; hipF = 70; spr = 12; torso = 34; head = -10; sh0 = -25; sh1 = 35; ro0 = 22; ro1 = 30; el0 = 30; el1 = 30; cls = MC_GRAPPLE; }
    if (air && !grab) {                                  // pop and tuck: arms up, legs gather under the board
        float k = air_t < 6 ? air_t / 6.0f : 1;
        ph = (0.96f - 0.18f * k) * h; hipB = 30 + 36 * k; hipF = 40 + 40 * k; spr = 10; torso = 14 + 6 * k; head = -8; sh0 = 40 + 40 * k; sh1 = 50 + 30 * k; ro0 = 70; ro1 = 62; el0 = 24; el1 = 24; cls = MC_AERIAL;
        float fl = fabsf(bc[0] - bt[0]) + fabsf(bc[1] - bt[1]) + fabsf(bc[2] - bt[2]);
        if (fl > 6) { lift = -0.30f; ph = 0.80f * h; hipF = 78; hipB = 70; }   // board spins under the feet while the legs are pulled up
        brollx = 0;
    }
    if (grab > 0) {
        const Grab *g = &GRABS[grab - 1];
        /* each grab carries its own pelvis height now: the shared 0.52 with 70 to 100 degree hips read as a squat */
        ph = g->body * h; hipB = g->hipB; hipF = g->hipF; spr = 16; torso = g->torso; head = -14;
        sh0 = 30; sh1 = 30; ro0 = 40; ro1 = 40; el0 = 30; el1 = 30;
        if (g->hand) { sh1 = g->sh; ro1 = g->roll; el1 = 5; sh0 = 10; ro0 = 80; } else { sh0 = g->sh; ro0 = g->roll; el0 = 5; sh1 = 10; ro1 = 80; }
        lift = g->lift; bpitch = g->pitch; byaw = g->byaw; cls = MC_AERIAL;
    }
    if (grind >= 0) {
        float gs = gbal;
        ph = 0.66f * h; hipB = 34; hipF = 46; spr = 10; torso = 12 + gs * 5; sh0 = 12; sh1 = 22; ro0 = 62 + gs * 26; ro1 = 62 - gs * 26; el0 = 20; el1 = 20; bank = gs * 9; cls = MC_DODGE;
        if (gtype == 1) { bpitch = -20; hipB = 55; hipF = 18; ph = 0.68f * h; }          // 5-0: nose up
        if (gtype == 2) { bpitch = 20; hipB = 18; hipF = 55; ph = 0.68f * h; }           // nosegrind: tail up
        if (gtype == 3) { byaw = 90; ph = 0.62f * h; torso = 16; }                        // boardslide: board across the rail
        if (gtype == 4) { byaw = 90; bpitch = 22; ph = 0.64f * h; }                       // lipslide
        if (gtype == 7) { byaw = 90; bpitch = -22; ph = 0.64f * h; }                      // tailslide
        if (gtype == 12) { byaw = 90; bpitch = 26; ph = 0.62f * h; torso = 20; hipB = 20; hipF = 55; }   // noseblunt slide
        if (gtype == 13) { byaw = 90; bpitch = -26; ph = 0.62f * h; torso = 20; hipB = 55; hipF = 20; }  // blunt slide
        if (gtype == 5 || gtype == 6) { bpitch = 12; torso += 6; }                        // smith and feeble lean
        if (gtype == 8 || gtype == 14) { bpitch = -10; torso += 8; }                      // crooked and overcrook
        if (gtype == 9) { byaw = 70; ph = 0.62f * h; torso = 18; }                        // hurricane
        if (gtype == 10 || gtype == 11) { byaw = 45; bpitch = 18; ph = 0.64f * h; }       // salad and suski
        if (IS_LIP(gtype)) {
            ph = 0.72f * h; hipB = 26; hipF = 30; sh0 = 30; sh1 = 30;
            if (gtype == LIP_BASE + 3) { ph = 0.82f * h; hipB = 18; hipF = 18; torso = -20; bpitch = 58; byaw = 20; sh0 = 100; sh1 = 100; el0 = 10; el1 = 10; }   // mute invert
            if (gtype == LIP_BASE + 2) { byaw = 90; bpitch = 26; ph = 0.62f * h; torso = 20; hipB = 20; hipF = 55; }                                            // disaster
            if (gtype == LIP_BASE + 7) { byaw = 90; bpitch = -22; ph = 0.62f * h; torso = 16; }                                                                // 180 bs rock n roll
            if (gtype == LIP_BASE + 5) { ph = 0.82f * h; sh0 = 120; sh1 = 20; bpitch = 40; }                                                              // handplant: hand down on the coping
        }
        lift = 0.0f;
    }
    if (manual) {
        ph = 0.80f * h; torso = 10 - mbal * 6; sh0 = 25; sh1 = 25; ro0 = 60 + mbal * 20; ro1 = 60 - mbal * 20; bank = mbal * 6; cls = MC_DODGE;
        bpitch = manual > 0 ? -14.0f : 14.0f; hipB = manual > 0 ? 30 : 12; hipF = manual > 0 ? 12 : 30;
    }
    if (flat_t > 0) {                       /* a flatland row holds its own look for a moment */
        float ft = flat_t / 36.0f;
        if (flat_id == 1) { ph = 0.60f * h; hipB = 70; hipF = 70; bpitch = 26 * ft; }           /* pogo */
        else if (flat_id == 2) { ph = 0.99f * h; hipB = 4; hipF = 4; sh0 = 150; sh1 = 150; }    /* handstand */
        else if (flat_id == 3) { ph = 0.70f * h; bpitch = -28 * ft; ro0 += 30 * ft; }            /* casper */
        else if (flat_id == 0) { bpitch = 20 * ft; byaw = 90 * ft; }                           /* half cab impossible */
        else if (flat_id == 6) { bpitch = -20 * ft; byaw = 80 * ft; }                          /* anticasper */
        else if (flat_id == 7) { bpitch = 14 * ft; byaw = 40 * ft; }                           /* to rail */
        else if (flat_id == 8) { byaw = 120 * ft; }                                            /* finger flip 180 */
        else if (flat_id == 9) { bpitch = 26 * ft; ro0 += 26 * ft; }                           /* handflip */
        else { bpitch += 18 * ft; }                                                            /* truck stand, switchfoot pogo */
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
    if (bail_t) {                                       // tumbling off the board
        float bt_ = 75 - bail_t;
        t.body = bt_ < 28 ? -90.0f * (bt_ / 28.0f) : -90; t.py = -MAT_Y - 0.9f + 0.1f; t.sh[0] = t.sh[1] = 120; t.kn[0] = 30; t.kn[1] = 10; t.hip[0] = t.hip[1] = 10; t.torso = 0;
        if (bt_ < 28) t.py = -MAT_Y + (0.9f - 0.9f * bt_ / 28.0f) * 0.0f - 0.9f * bt_ / 28.0f * 0.55f + 0.1f;
        static int lastbail;
        if (!lastbail) { motion_hit(&sk_m, 1.0f); motion_fall(&sk_m, 0.5f, 2.0f); }
        lastbail = bail_t == 75 ? 0 : 1; if (bail_t == 1) lastbail = 0;
        motion_step(&sk_m, &t, MC_FALL, &p);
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
    } else if (air) { float tp = vy * 220; if (tp > 40) tp = 40; if (tp < -40) tp = -40; if (vert) tp *= 0.8f; pitch_s += (tp - pitch_s) * 0.15f; roll_s *= 0.9f; }
    else { pitch_s *= 0.8f; roll_s *= 0.8f; }
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(5)); glBindTexture(0, 0);
    if (!bail_t) {
        glPushMatrix();
        glTranslatef(sx * SC, sy * SC, sz * SC);
        glRotateY(yawvis);
        glRotateX(-pitch_s); glRotateZ(roll_s);
        if (body_ang) glRotateX(body_ang);                              /* a backflip or a front flip turns the whole body */
        glPushMatrix(); glTranslatef(0, base_board * SC, 0);
        glRotateY(byaw);
        float savedp = board_pitch_extra; board_pitch_extra += bpitch;
        draw_board(lift);
        board_pitch_extra = savedp;
        glPopMatrix(1);
        draw_wrestler(skater, 0, 0, 80 + byaw, &p, 2);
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
        draw_wrestler(skater, 0, 0, 80, &p, 2);
        glPopMatrix(1);
        glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(5)); glBindTexture(0, 0);
        glPushMatrix();
        glTranslatef(bx_w * SC, by_w * SC, bz_w * SC); glRotateY(yawvis + bspin * (75 - bail_t)); glRotateZ(bspin * 3 * (bail_t > 40 ? 1 : 0) * (75 - bail_t) * 0.2f);
        draw_board(0);
        glPopMatrix(1);
    }
    if (!bail_t && fabsf(gz) < 0.4f && fabsf(gx) < 0.4f) {                       // blob shadow on the ground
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
    {   /* the pedestrian: he walks the flat and lies down when he is hit */
        const Look *lk = cast_look(C_DEX); Pose q; memset(&q, 0, sizeof q);
        float s = sinf(frame * 0.15f);
        q.hip[0] = 24 * s; q.hip[1] = -24 * s; q.sh[0] = 8 - 22 * s; q.sh[1] = 8 + 22 * s;
        q.roll[0] = q.roll[1] = 10; q.el[0] = q.el[1] = 14; q.py = -MAT_Y;
        if (ped_down_t) { q.body = -90; q.py = -MAT_Y - 0.3f; }
        draw_wrestler(lk, ped_x, ped_z, frame * 1.5f, &q, 3);
    }
    pk_draw();
    glFlush(0);
}

/* 0..14 on a rail or ledge (the 15 grinds in table order), 20..27 lip tricks on the coping. Name and points come
 * from the shared move book; these two lists are only a fallback for a type outside the table. */
static const char *GRIND_N[18] = { "50-50", "NOSEGRIND", "5-0 GRIND", "BOARDSLIDE", "NOSESLIDE", "SMITH GRIND", "CROOKED GRIND", "HURRICANE", "LIPSLIDE", "FEEBLE GRIND", "AXLE STALL", "ROCK TO FAKIE", "DISASTER", "NOSE STALL", "DARKSLIDE", "TAILSLIDE", "INVERT", "BLUNTSLIDE" };
static const int GRIND_P[18] = { 100, 140, 140, 180, 200, 260, 280, 300, 240, 260, 220, 280, 320, 340, 900, 220, 360, 340 };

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
static const Trick *flip_trick(int dirx, int diry, u32 kh, int again)
{
    int code = again ? (diry < 0 ? 18 : 17) : flip_code(dirx, diry, kh);
    const Trick *t = trick_by_input(TT_FLIP, code);
    return t ? t : trick_by_input(TT_FLIP, 0);
}
static const Trick *gtrick(int g) { if (IS_LIP(g)) return trick_nth(TT_LIP, g - LIP_BASE); return (g >= 0 && g < 15) ? trick_nth(TT_GRIND, g) : 0; }
static const char *gname(int g) { const Trick *t = gtrick(g); return t ? t->name : (g >= 0 && g < 18 ? GRIND_N[g] : GRIND_N[0]); }
static const char *type_name(int t) { static const char *N[8] = { "GRAB", "FLIP", "GRIND", "MANUAL", "MISC", "LIP", "FLATLAND", "TOUCH" }; return (t >= 0 && t < 8) ? N[t] : "?"; }
static int gpts(int g) { const Trick *t = gtrick(g); return t ? t->pts : (g >= 0 && g < 18 ? GRIND_P[g] : GRIND_P[0]); }
/* the two families are 15 rail grinds (gtype 0..14) and 8 lip tricks (gtype 20..27) */
static const int RAIL_CYCLE[15] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14 };
static const int LIP_CYCLE[8] = { 20, 21, 22, 23, 24, 25, 26, 27 };
/* every name and point on the book page comes from here, so a row is the move the pad plays */
static void add_row(int type, int n) { const Trick *t = trick_nth(type, n); if (t) add_trick(t->name, t->pts); }

/* held = 1 means X is held, not pressed this frame. A held X is meant to catch a rail the board comes down onto; it used
 * to snap to the coping from two metres away while the skater was still rolling up the transition, so a vert air was a
 * grind before it started. A held X now needs the board on the line (0.5 m), and while the skater is still rising it
 * cannot catch a coping at all: the air happens first, the grind comes on the way down. */
static int try_grind(u32 kh, int dirx, int held)          // snap to the nearest rail / ledge / coping line
{
    if (held && air && vy > -0.03f) return 0;             /* hold X: only on the way down, not at the top of the air */
    for (int i = 0; i < n_rails; i++) {
        const Rail *r = &rails[i];
        float rx = r->x1 - r->x0, rz = r->z1 - r->z0, len = sqrtf(rx * rx + rz * rz);
        float t = ((sx - r->x0) * rx + (sz - r->z0) * rz) / (len * len);
        if (t < 0.02f || t > 0.98f) continue;          /* not at the very ends, or a board that pops off an end re-locks in place */
        if (i == g_last && g_left) continue;          /* the rail just left: ride away from it before it can catch again */
        if (still_t && r->kind == 2) continue;        /* just dropped in: do not grab the same coping again */
        float px = r->x0 + rx * t - sx, pz = r->z0 + rz * t - sz, d2 = px * px + pz * pz;
        /* A vert air is pinned 0.1 m from the coping line, so a held X used to take the lip from two metres up on every
         * descent: the air became a grind. A held X may only take the coping when the board is nearly on it. */
        if (held && r->kind == 2 && sy > r->h + 0.45f) continue;
        if (d2 < (held ? 1.0f : 4.6f) && sy > r->h - 0.8f && sy < r->h + 2.2f) {   /* a forgiving snap, not a pixel-perfect line-up. A held X reaches 1 m, so the lip a vert air comes down 0.35 m inside can be taken. */
            grind = i; gpos = t * len; gbal = 0; gvel = 0; grab = 0; air = 0; vert = 0; manual = 0; grind_t = 0; endless_done = 0;
            if (spd < 0.12f) spd = 0.12f;                       /* on a rail he always travels: locking on from a standstill
                                                                 * used to leave him stuck on the spot until the rail ended */
            gdir = (sinf(yaw / DEG) * rx + cosf(yaw / DEG) * rz) >= 0 ? 1 : -1;
            yaw = atan2f(rx * gdir, rz * gdir) * DEG; yawvis = yaw;
            { int dn = dirn(dirx, (kh & KEY_UP) ? 1 : (kh & KEY_DOWN) ? -1 : 0);   /* the pad picks the trick, the list is the owner's */
              float along = fabsf(sinf(yaw / DEG) * rx + cosf(yaw / DEG) * rz) / (len > 0.01f ? len : 1.0f);
              /* X plus a direction on the coping picks the lip trick; X alone is a coping grind that travels
               * along the lip, so a vertical ramp grind never stops the skater on the spot. */
              if (r->kind == 2 && dn >= 1 && dn <= 6) { gtype = LIP_BASE + dn; stall_t = 0; hp_done = 0; }
              else if (r->kind == 2) { gtype = along > 0.55f ? 0 : 3; stall_t = 0; hp_done = 0; }
              else if (dn == 1) gtype = 2;      /* UP: nosegrind */
              else if (dn == 2) gtype = 1;      /* DOWN: 5-0 */
              else if (dn == 3) gtype = 4;      /* LEFT: lipslide */
              else if (dn == 4) gtype = 7;      /* RIGHT: tailslide */
              else if (dn == 5) gtype = 8;      /* UP+LEFT: crooked */
              else if (dn == 6) gtype = 14;     /* UP+RIGHT: overcrook */
              else if (dn == 7) gtype = 6;      /* DOWN+LEFT: feeble */
              else if (dn == 8) gtype = 5;      /* DOWN+RIGHT: smith */
              else {                                                /* X alone: parallel is a 50-50, across is a boardslide */
                  gtype = along > 0.55f ? 0 : 3;
              }
              add_trick(gname(gtype), gpts(gtype)); }
            gtap_t = 0; stall_t = 0;
            board_reset(); special_on = 0;
            return 1;
        }
    }
    return 0;
}

/* Ollie onto the coping and grind it. Without this the air check at the lip threw the skater back down the ramp,
 * so a hop at the top of the transition was a knock back and never a grind. X catches the coping from a little way
 * off; with no X only the board touching the pipe, coming down, locks on. */
static int cope_catch(u32 kh)
{
    int wantx = (kh & KEY_X) != 0;
    for (int i = 0; i < n_rails; i++) {
        const Rail *r = &rails[i];
        if (r->kind != 2) continue;
        float rx = r->x1 - r->x0, rz = r->z1 - r->z0, len = sqrtf(rx * rx + rz * rz);
        float t = ((sx - r->x0) * rx + (sz - r->z0) * rz) / (len * len);
        if (t < 0 || t > 1) continue;
        if (i == g_last && g_left) continue;          /* the coping just left: ride away before it can catch again */
        if (still_t) continue;                         /* just dropped in: do not stick to the coping again */
        float px = r->x0 + rx * t - sx, pz = r->z0 + rz * t - sz, d2 = px * px + pz * pz;
        if (wantx) { if (vy > -0.03f || d2 > 1.0f) continue; }    /* held X catches the coping on the way down, never at or above the top of the air. 1.0 m: a vert air is pinned 0.35 m inside the lip, so 0.6 m never reached it and the lip could not be ground. */
        else if (!(vy <= 0.01f && d2 < 0.05f && !vert)) continue;   /* board on the pipe and coming down */
        if (sy < r->h - (wantx ? 1.0f : 0.35f) || sy > r->h + (wantx ? 0.75f : 0.9f)) continue;   /* a held X takes the lip from just above it */
        grind = i; gpos = t * len; gbal = 0; gvel = 0; grab = 0; air = 0; vert = 0; manual = 0; vy = 0; grind_t = 0; endless_done = 0;
        gdir = (sinf(yaw / DEG) * rx + cosf(yaw / DEG) * rz) >= 0 ? 1 : -1;
        yaw = atan2f(rx * gdir, rz * gdir) * DEG; yawvis = yaw;
        { int dx = (kh & KEY_RIGHT) ? 1 : (kh & KEY_LEFT) ? -1 : 0;
          int dn = dirn(dx, (kh & KEY_UP) ? 1 : (kh & KEY_DOWN) ? -1 : 0);
          if (dn >= 1 && dn <= 6) { gtype = LIP_BASE + dn; stall_t = 0; hp_done = 0; }   /* a direction on the coping: the 8 lip rows */
          else {   /* X alone on the coping: a grind that travels along the lip, not a stall in one spot */
              float along = fabsf(sinf(yaw / DEG) * rx + cosf(yaw / DEG) * rz) / (len > 0.01f ? len : 1.0f);
              gtype = along > 0.55f ? 0 : 3; stall_t = 0; hp_done = 0;
          }
          add_trick(gname(gtype), gpts(gtype)); }
        gtap_t = 0;
        board_reset(); special_on = 0;
        return 1;
    }
    return 0;
}

static void land(void)
{
    int ah = air_t, fromvert = vert; air = 0; vert = 0; vy = 0; grab = 0; air_t = 0; vturn_done = 0; sfx(SFX_LAND);
    float err = fabsf(bc[0] - bt[0]) + fabsf(bc[1] - bt[1]) + fabsf(bc[2] - bt[2]);
    float sp = fmodf(fabsf(spin), 180.0f); if (sp > 90) sp = 180 - sp;
    /* The spin is named with the trick it was made with, as the Tony Hawk scoreboard does: 540 KICKFLIP,
     * 360 HEELFLIP, 720 INDY. With no flip or grab it is a plain 180 / 360 / 900 SPIN. */
    int half = (int)(fabsf(spin) + 132) / 180;   /* the reference banks a half turn up to 132 degrees past it */
    char spin_name[48] = "";
    if (half) { if (air_last[0]) snprintf(spin_name, sizeof spin_name, "%d %s", half * 180, air_last); else sprintf(spin_name, "%d SPIN", half * 180); }
    /* The heading the board travelled on, whatever the body did in the air. A body turn never steers the board,
     * so a 360 lands just like it left, and a vert air that still points up the wall is turned back down it (the
     * forced 180 of every Tony Hawk game). yawvis is left alone on a vert landing, so the board swings round over
     * a few frames instead of snapping. */
    float travel = yaw - spin; spin = 0;
    if (fromvert && cosf(travel / DEG) * (sz < 0 ? -1.0f : 1.0f) > 0.0f) travel += 180.0f;
    while (travel > 360) travel -= 360; while (travel < -360) travel += 360;
    yaw = travel;
    if (fromvert) { spd += ah * 0.0014f; if (spd > 0.44f) spd = 0.44f; }   /* a big air comes back with the speed it earned, so you can pump the next wall */
    spin_acc = 0; air_last[0] = 0;
    /* Tony Hawk's landing rule: a spin never bails. Only a flip that is nowhere near round (26 degrees in the
     * reference) puts you down, and a spin that comes up short simply scores fewer half turns. Our old test
     * bailed a spin more than 70 degrees off square, which at a fast rate was one frame of timing. */
    if (err > 42) { bail(); return; }
    if (spin_name[0]) {
        /* The spin pays a multiplier, as the reference does: 180 1.5x, 360 2x, 540 3x, 720 5x, 900 9x, and two
         * more for every half turn past that. */
        static const int SPIN_MULT[6] = { 0, 15, 20, 30, 50, 90 };
        int m = half < 6 ? SPIN_MULT[half] : 90 + (half - 5) * 20;
        add_trick(spin_name, 100 * m / 10);
    }
    /* A vert air paid nothing on its own: rolling up the wall and flying out of it scored zero unless a flip or a grab
     * was pressed, so the biggest move in the park did not show on the scoreboard. The Tony Soprano skater pays for the
     * height, and this one does too now: 22 frames of air is a vert air, 44 is a big one. */
    if (fromvert && ah > 22) add_trick(ah > 44 ? "BIG AIR" : "VERT AIR", ah * 4);
    /* landing grade: a board that comes round square and a straight landing pay more. The grade is the flip error, as
     * the reference has it; where the spin stopped is not a fault, because the reference never punishes a spin (a spin
     * never bails and never makes a landing sloppy), so the spin only nudges the grade by a fifth of a step. */
    if (ah > 12 && combo_n) { float q = err / 42.0f + sp / 400.0f; if (q < 0.35f) add_trick("PERFECT LANDING", 120); else if (q > 0.8f) add_trick("SLOPPY LANDING", 15); }
    board_reset(); if (!fromvert) yawvis = yaw;
    if (ln_air) { ln_air = 0; bank_t = 40; } else bank_t = 18;   /* TSPP style: the combo stays open for a moment on any clean landing, so a revert, an ollie or a manual can link it on */
    rev_t = 12;
}

/* The move list: SELECT in a run opens it and pauses the clock. Every row is a move this engine really does on
 * this pad. The owner could not find the grabs, the spins or the handplant without it. */
typedef struct { const char *title; int n; const char *row[12][2]; } MovePage;
static const MovePage MOVES[] = {
    { "SKATER AND BOARD CONTROLS", 12, {
        { "UP", "PUSH, ROLL FASTER" },
        { "LEFT/RIGHT", "STEER, TURN THE BOARD" },
        { "DOWN", "BRAKE, ROLL BACK" },
        { "B", "OLLIE. HOLD IT: CROUCH" },
        { "Y + DIR", "FLIP, THEN DIR: SPIN" },
        { "A + DIR", "GRAB TRICK. HOLD A" },
        { "X + DIR", "GRIND OR LIP TRICK" },
        { "UP, DOWN", "MANUAL (DN, UP: NOSE)" },
        { "LEFT / RIGHT", "SPIN IN THE AIR" },
        { "R", "REVERT AFTER A LANDING" },
        { "TOUCH BY HEIGHT", "3 TOUCH SPECIALS" },
        { "SELECT", "THIS LIST: ALL 107 MOVES" },
    } },
    { "FLIP TRICKS (IN THE AIR)", 12, {
        { "Y ALONE", "KICKFLIP" },
        { "UP + Y", "IMPOSSIBLE" },
        { "DOWN + Y", "HEELFLIP" },
        { "LEFT + Y", "POP SHOVE-IT" },
        { "RIGHT + Y", "FS POP SHOVE-IT" },
        { "UP + LEFT + Y", "VARIAL KICKFLIP" },
        { "UP + RIGHT + Y", "VARIAL HEELFLIP" },
        { "DOWN + LEFT + Y", "HARDFLIP" },
        { "DOWN + RIGHT + Y", "INWARD HEELFLIP" },
        { "L + UP + Y", "360 FLIP" },
        { "L + DOWN + Y", "LASER FLIP" },
        { "R + UP + Y", "NIGHTMARE FLIP" },
    } },
    { "GRAB TRICKS (HOLD A + DIR)", 12, {
        { "A ALONE OR HELD", "INDY" },
        { "L + A", "MELON" },
        { "R + A", "NOSE GRAB" },
        { "UP + A", "TAIL GRAB" },
        { "DOWN + A", "METHOD" },
        { "LEFT + A", "BENIHANA" },
        { "RIGHT + A", "COFFIN" },
        { "UP + LEFT + A", "SACKTAP" },
        { "UP + RIGHT + A", "JUDO" },
        { "DOWN + LEFT + A", "FINGERFLIP" },
        { "DOWN + RIGHT + A", "ROAST BEEF" },
        { "A TWICE / + DOWN", "NOSEBONE / CRAIL" },
    } },
    { "GRIND TRICKS (X + DIR)", 11, {
        { "X ALONG RAIL", "50-50" },
        { "X ACROSS RAIL", "BOARDSLIDE" },
        { "UP + X", "NOSEGRIND" },
        { "DOWN + X", "5-0" },
        { "LEFT + X", "LIPSLIDE" },
        { "RIGHT + X", "TAILSLIDE" },
        { "UP + LEFT + X", "CROOKED" },
        { "UP + RIGHT + X", "OVERCROOK" },
        { "DOWN + LEFT + X", "FEEBLE" },
        { "DOWN + RIGHT + X", "SMITH" },
        { "X TWICE", "NEXT GRIND: 15 IN ALL" },
    } },
    { "LIP TRICKS ON THE COPING", 9, {
        { "X AT THE LIP", "NOSESTALL" },
        { "UP + X", "GYMNAST PLANT" },
        { "DOWN + X", "EGGPLANT" },
        { "LEFT + X", "AXLE STALL" },
        { "RIGHT + X", "MUTE INVERT" },
        { "UP + LEFT + X", "HANDPLANT" },
        { "UP + RIGHT + X", "180 BS ROCK N ROLL" },
        { "X TWICE", "DISASTER" },
        { "B OR DOWN AT LIP", "DROP IN. ACID DROP" },
    } },
    { "MANUALS AND FLATLAND", 12, {
        { "UP, DOWN", "MANUAL" },
        { "DOWN, UP", "NOSE MANUAL" },
        { "X, X IN MANUAL", "POGO" },
        { "A, A IN MANUAL", "HANDSTAND" },
        { "Y, Y IN MANUAL", "CASPER" },
        { "Y + X IN MANUAL", "TRUCKSTAND" },
        { "X + A IN MANUAL", "SWITCHFOOT POGO" },
        { "B + Y IN MANUAL", "HALF CAB IMPOSSIBLE" },
        { "L + Y IN MANUAL", "ANTICASPER" },
        { "L + X IN MANUAL", "TO RAIL" },
        { "R + Y IN MANUAL", "FINGER FLIP 180" },
        { "R + X IN MANUAL", "HANDFLIP" },
    } },
    { "AIR MOVES", 10, {
        { "B + UP IN THE AIR", "BACKFLIP" },
        { "B + UP TWICE", "DOUBLE BACKFLIP" },
        { "B + DOWN IN THE AIR", "FRONT FLIP" },
        { "B + DOWN TWICE", "DOUBLE FRONT FLIP" },
        { "A AT THE WALL", "FOOTPLANT" },
        { "B AT THE WALL", "WALLPLANT" },
        { "B OVER THE SPINE", "SPINE TRANSFER" },
        { "DOWN IN A LIP STALL", "ACID DROP" },
        { "B AFTER A BAIL", "FREAK OUT" },
        { "TOUCH BY HEIGHT", "TOUCH SPECIALS" },
    } },
    { "GROUND, WALL AND PROPS", 12, {
        { "UP, UP, LET B GO", "BONELESS" },
        { "UP, LET B GO", "NO COMPLY" },
        { "A + DOWN ON FLAT", "AGGRO KICK" },
        { "B + LEFT", "NOSE PIVOT" },
        { "B + RIGHT", "PIVOT" },
        { "B DOWN A BANK", "ROLL" },
        { "B TWICE ON A BANK", "DOUBLE ROLL" },
        { "A AT THE BANK EDGE", "BANK DROP" },
        { "HOLD X AT THE WALL", "WALLRIDE" },
        { "LEFT/RIGHT ON WALL", "NATAS SPIN" },
        { "Y NEAR THE PED", "PED PROPS" },
        { "HIT THE PED", "PED KNOCKDOWN" },
    } },
    { "LONG HOLDS", 2, {
        { "1 SEC IN A MANUAL", "HOLD, 40 POINTS" },
        { "3 SEC ON A RAIL", "ENDLESS, 140 POINTS" },
    } },
    { "SPECIALS: GOLD BAR FULL", 5, {
        { "Y + HELD A", "JABRONI DRIVER" },
        { "UP, DOWN + Y", "DOUBLE KICKFLIP INDY" },
        { "UP, DOWN + X", "1-2-3-4 MANUAL (MANUAL)" },
        { "RIGHT, DOWN + A", "THE 900" },
        { "DOWN, RIGHT + X", "5-0 OVERTURN (ON 5-0)" },
    } },
};
#define NMOVES ((int)(sizeof MOVES / sizeof MOVES[0]))
static void moves_screen(void)
{
    int page = 0, tpage = 0, sel = 0, dirty = 1;
    #define BOOK_ROWS 10
    #define BOOK_PAGES ((TRICK_COUNT + BOOK_ROWS - 1) / BOOK_ROWS)
    #define BOOK_SEL_MAX (tpage * BOOK_ROWS + BOOK_ROWS <= TRICK_COUNT ? BOOK_ROWS - 1 : TRICK_COUNT - tpage * BOOK_ROWS - 1)
    for (;;) {
        frame++;
        if (dirty) {
            dirty = 0;
            u16 *real = fb; fb = ui_back;              /* draw off screen, then one copy: no flicker */
            for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(3, 2 + y / 48, 6 + y / 24));
            fill_rect(fb, 0, 0, 256, 20, RGB15(18, 6, 26)); fill_rect(fb, 0, 20, 256, 21, RGB15(8, 28, 12));
            draw_text_c(fb, font_big_bin, 128, 2, "MOVE LIST", RGB15(31, 31, 31));
            if (page == NMOVES) {                                  /* the move book: all 107 tricks from the shared table */
                draw_text(fb, font_ui_bin, 6, 26, "MOVE BOOK: 107 TRICKS, 8 TYPES", RGB15(12, 31, 14));
                { char pg[16]; sprintf(pg, "%d/%d", tpage + 1, BOOK_PAGES); draw_text(fb, font_ui_bin, 222, 26, pg, RGB15(31, 24, 8)); }
                for (int i = 0; i < BOOK_ROWS; i++) {
                    int n = tpage * BOOK_ROWS + i; if (n >= TRICK_COUNT) break;
                    const Trick *t = &TRICKS[n];
                    int y = 34 + i * 11;
                    if (i == sel) { fill_rect(fb, 2, y - 1, 253, y + 9, RGB15(10, 15, 32)); draw_text(fb, font_ui_bin, 4, y, ">", RGB15(12, 31, 14)); }
                    char nm[24]; snprintf(nm, 21, "%s", t->name); draw_text(fb, font_ui_bin, 12, y, nm, RGB15(31, 24, 8));
                    draw_text(fb, font_ui_bin, 130, y, t->key, RGB15(12, 31, 14));   /* the button for this row, always on screen */
                    { char pt[8]; sprintf(pt, "%d", t->pts); draw_text(fb, font_ui_bin, 232, y, pt, RGB15(24, 25, 31)); }
                }
                { const Trick *t = &TRICKS[tpage * BOOK_ROWS + (sel > BOOK_SEL_MAX ? BOOK_SEL_MAX : sel)];
                  draw_text(fb, font_ui_bin, 6, 148, t->how, RGB15(31, 28, 10));
                  char l3[48]; snprintf(l3, 40, "%s %d: %s", type_name(t->type), t->pts, t->name); draw_text(fb, font_ui_bin, 6, 160, l3, RGB15(22, 24, 30)); }
            } else {
            const MovePage *P = &MOVES[page];
            draw_text(fb, font_ui_bin, 6, 26, P->title, RGB15(12, 31, 14));
            { char pg[12]; sprintf(pg, "%d/%d", page + 1, NMOVES); draw_text(fb, font_ui_bin, 222, 26, pg, RGB15(31, 24, 8)); }
            for (int i = 0; i < P->n; i++) {
                char k[24]; snprintf(k, 18, "%s", P->row[i][0]);   /* 17 letters fit left of the move column; a longer line would overlap it */
                draw_text(fb, font_ui_bin, 6, 36 + i * 11, k, RGB15(31, 24, 8));
                draw_text(fb, font_ui_bin, 116, 36 + i * 11, P->row[i][1], RGB15(24, 25, 31));
            }
            }
            draw_text(fb, font_ui_bin, 6, 178, page == NMOVES ? "UP/DOWN: PICK   LEFT/RIGHT: PAGE   B: BACK" : "LEFT/RIGHT: PAGE   SELECT OR B: BACK", RGB15(18, 19, 24));
            fb = real; ui_flip(fb);
        }
        input_scan();
        u32 kd = keys_down();
        if (kd & (KEY_SELECT | KEY_B | KEY_START)) return;
        if (page == NMOVES) {
            int mx = BOOK_SEL_MAX; if (mx < 0) mx = 0;
            if (kd & KEY_UP) { sel = sel > 0 ? sel - 1 : mx; dirty = 1; }
            if (kd & KEY_DOWN) { sel = sel < mx ? sel + 1 : 0; dirty = 1; }
        }
        if (kd & (KEY_RIGHT | KEY_R)) { if (page == NMOVES) { if (tpage + 1 < BOOK_PAGES) tpage++; else { page = 0; tpage = 0; } sel = 0; } else page = (page + 1) % (NMOVES + 1); dirty = 1; }
        if (kd & (KEY_LEFT | KEY_L)) { if (page == NMOVES) { if (tpage) tpage--; else page = NMOVES - 1; sel = 0; } else page = (page + NMOVES) % (NMOVES + 1); dirty = 1; }
        if (kd & KEY_TOUCH) { touchPosition tp; touch_get(&tp);
            if (page == NMOVES && tp.py < 150) return;
            if (tp.py >= 150) { if (tp.px < 128) page = (page + NMOVES - 1) % NMOVES; else page = (page + 1) % NMOVES; sel = 0; dirty = 1; }
            else return; }
        swiWaitForVBlank();
    }
}

static void skate_run(const Look *who)
{
    lim_x = big ? BIG_X : PARK_X; cop_z = big ? BIG_Z : 14.0f;      /* the level in play sets the wall and coping */
    rails = big ? RAILS_BIG : RAILS; n_rails = big ? NRB : NRAIL;
    if (!dl_park) build_park();
    if (big && !dl_wh) build_warehouse();
    skater = who;
    sx = big ? 0 : 3.5f; sz = big ? 12 : 3; sy = 0; vy = 0; yaw = 180; yawvis = 180; camyaw = 180; spd = 0; air = 0; vert = 0; grind = -1; grab = 0; bail_t = 0; manual = 0;
    vz_air = 0; vturn_done = 0;
    score = combo_pts = combo_n = special = letters = did_dumpster = 0; combo_str[0] = 0; msg_t = 0; timer = 120 * 60; special_on = 0;
    pitch_s = roll_s = spin = 0; board_reset(); sk_m.init = 0; crouch = 0; ln_air = 0; bank_t = 0; pk_place();
    spin_acc = 0; air_last[0] = 0;
    atap_t = flat_t = flat_id = body_t = body_dir = grind_t = hold_done = endless_done = bank_tap_t = touch_cd = wall_done = 0;
    man_tap = man_tap_t = up2_t = 0; g_last = -1; g_left = 0; still_t = 0;
    body_ang = 0; manual_t = 0; ped_down_t = 0; ped_near = 0; ped_x = 0; ped_z = 6.0f;
    int prev_bgm = bgm_now(); bgm_start(5);                  /* punk rock for the run */
    say(big ? "THE WAREHOUSE!" : "2 MINUTE RUN. GO!");
    while (timer > 0) {
        frame++; timer--;
        input_scan();
        u32 kd = keys_down(), kh = keys_held(), ku = keysUp();
        if (kd & KEY_START) break;
        if (kd & KEY_SELECT) { moves_screen(); ui_flip(fb); input_scan(); }
        /* TOUCH specials: a tap on the lower screen, by height */
        if ((kd & KEY_TOUCH) && !touch_cd) { touchPosition tp; touch_get(&tp); add_row(TT_TOUCH, tp.py > 128 ? 0 : tp.py >= 64 ? 1 : 2); touch_cd = 30; }
        if (msg_t) msg_t--;
        if (bank_t && !air && grind < 0 && !manual && !bail_t && --bank_t == 0) bank();   /* the combo banks once the line stops */
        int dirx = (kh & KEY_RIGHT) ? 1 : (kh & KEY_LEFT) ? -1 : 0;
        int diry = (kh & KEY_UP) ? 1 : (kh & KEY_DOWN) ? -1 : 0, manual_start = 0;
        { int dnow = (kd & KEY_UP) ? 1 : (kd & KEY_DOWN) ? 2 : (kd & KEY_LEFT) ? 3 : (kd & KEY_RIGHT) ? 4 : 0;   /* the last two pad presses, for the special sequences */
          if (seq_t) seq_t--; if (dnow) { seq_b = seq_a; seq_a = dnow; seq_t = 40; } }
        for (int i = 0; i < 3; i++) { float d = bt[i] - bc[i]; float st = 30; bc[i] += d > st ? st : d < -st ? -st : d; }   /* the board turns faster, so a flip made late in a short air still comes round before the landing */
        /* frame timers for the move book rows, and the body flip */
        if (atap_t) atap_t--;
        if (bank_tap_t) bank_tap_t--;
        if (flat_t) flat_t--;
        if (touch_cd) touch_cd--;
        if (body_t) { body_ang += (360.0f / 24.0f) * body_dir; if (--body_t == 0) body_ang = 0; }
        if (bail_t) {
            bx_w += bvx; bz_w += bvz; by_w += bvy; bvy -= 0.012f; if (by_w < 0.1f) { by_w = 0.1f; bvy = 0; bvx *= 0.9f; bvz *= 0.9f; bspin *= 0.9f; }
            if (kd & KEY_B) add_row(TT_MISC, 19);                        /* FREAK OUT: B after a bail */
            if (--bail_t == 0) { say(""); sy = 0; spd = 0; air = 0; vy = 0; board_reset(); pitch_s = roll_s = 0; body_ang = 0; body_t = 0; }
        }
        else if (grind >= 0) {
            const Rail *r = &rails[grind];          /* the rail table of the level in play: the warehouse has 12 rails, more than the park's 7 */
            float len = sqrtf((r->x1 - r->x0) * (r->x1 - r->x0) + (r->z1 - r->z0) * (r->z1 - r->z0));
            if (IS_RAIL(gtype)) gpos += gdir * (spd < 0.14f ? 0.14f : spd); else { stall_t++; spd = 0; }
            if (IS_LIP(gtype)) gvel = gvel * 0.9f + (rand() % 200 - 100) * 0.000008f + gbal * 0.0004f + (stall_t > 10 ? dirx : 0) * 0.004f;   /* a lip trick is a pose: it wobbles gently after the first ten frames, LEFT / RIGHT hold it */
            else gvel = gvel * 0.88f + (rand() % 200 - 100) * 0.000004f + gbal * 0.0006f + dirx * 0.0014f * (gdir < 0 ? -1 : 1);   /* damped: the old wobble had no damping at all and threw you off */
            gbal += gvel;
            combo_pts += IS_LIP(gtype) ? 7 : 4; grind_mult = 1;
            if (!endless_done && ++grind_t >= 180) { endless_done = 1; add_row(TT_MISC, 21); }   /* ENDLESS: three seconds on the rail */
            float t = gpos / len;
            sx = r->x0 + (r->x1 - r->x0) * t; sz = r->z0 + (r->z1 - r->z0) * t; sy = r->h;
            if (special_on) special_on--;
            /* up / down on the rail steps to the next grind instead of waiting for the end of it */
            if (IS_RAIL(gtype) && gtype < 15 && (kd & KEY_UP)) { gtype = (gtype + 1) % 15; add_trick(gname(gtype), gpts(gtype)); }
            else if (IS_RAIL(gtype) && gtype < 15 && (kd & KEY_DOWN)) { gtype = (gtype + 14) % 15; add_trick(gname(gtype), gpts(gtype)); }
            else if (gtype == 1 && special >= 100 && seq_t && seq_b == 2 && seq_a == 4 && (kd & KEY_X)) { special = 0; add_trick("5-0 OVERTURN", 1000); }   /* DOWN, RIGHT + X */
            else if (kd & (KEY_X | KEY_A)) {                            /* X or A twice on the rail or the lip: the next trick in that family, as the owner listed */
                if (gtap_t) {
                    const int *cyc = IS_LIP(gtype) ? LIP_CYCLE : RAIL_CYCLE;
                    int n = IS_LIP(gtype) ? 8 : 15, at = 0;
                    for (int k = 0; k < n; k++) if (cyc[k] == gtype) at = k;
                    gtype = cyc[(at + 1) % n];
                    if (IS_LIP(gtype)) { stall_t = 0; hp_done = 0; }
                    add_trick(gname(gtype), gpts(gtype));
                }
                gtap_t = 16;
            }
            if (gtap_t) gtap_t--;
            if (IS_LIP(gtype)) {                                       /* lip trick: hold the balance; A, or the time running out, drops in */
                if (fabsf(gbal) > 1.3f) bail();
                else if ((kd & KEY_A) && !hp_done) { int old = gtype; gtype = LIP_BASE + 5; gbal = 0; gvel = 0; hp_done = 1; if (old != LIP_BASE + 5) add_row(TT_LIP, 5); }   /* A in a stall: switch to the handplant pose */
                else if ((ku & KEY_B) || (kd & KEY_X) || (kd & KEY_DOWN) || stall_t >= 40) { grind = -1; air = 1; air_t = 0; vert = 0; vturn_done = 0; vy = 0.03f; spin = 0; spd = 0.13f;
                    /* A drop-in is a descent into the park, not a vert air. It used to be flagged vert, so the landing
                     * turned the skater round and sent him back up the same wall: he stalled, dropped in, stalled again,
                     * for the rest of the run (the owner's endless AXLE STALL / DROP IN score line). */
                    float sg = sz < 0 ? -1.0f : 1.0f; yaw = sg > 0 ? 180.0f : 0.0f; yawvis = yaw; sz = sg * (cop_z - 0.1f); vz_air = 0; add_row(TT_MISC, 2); still_t = 20; }   /* ACID DROP */
            }
            else if (fabsf(gbal) > 1.8f) bail();
            else if ((kd & KEY_Y)) {                                   /* flip out of the grind: keep rolling the way the rail runs */
                grind = -1; air = 1; air_t = 0; vy = 0.2f; spin = 0; vert = 0; spd = spd < 0.1f ? 0.1f : spd; yawvis = yaw; board_reset(); ln_air = 1;
                if (dirx) { bt[1] = 360 * dirx; add_trick("GRIND SHOVE-IT OUT", 120); } else { bt[2] = 360; add_trick("GRIND KICKFLIP OUT", 140); }
            }
            else if (t < 0 || t > 1 || (ku & KEY_B) || (kd & KEY_B)) {
                int pop = ((ku | kd) & KEY_B) != 0;
                grind = -1; air = 1; air_t = 0; vy = pop ? 0.2f : 0.08f; spin = 0; vert = 0; yawvis = yaw; ln_air = 1;
                if (pop) { add_trick("GRIND OLLIE OUT", 40); }
                if (r->kind == 2) {                                     /* off the coping: into the park, never out over the deck, and
                                                                         * not flagged vert, so the landing does not turn him back
                                                                         * up the wall into another stall */
                    float sg = sz < 0 ? -1.0f : 1.0f; vert = 0; vturn_done = 0; sz = sg * (cop_z - 0.1f); vy = pop ? 0.09f : 0.02f;
                    yaw = sg > 0 ? 180.0f : 0.0f; yawvis = yaw; spd = spd < 0.09f ? 0.09f : spd; vz_air = 0; still_t = 20;
                }
            }
        } else {
            if (!air) {
                // ----- on the ground / ramp surface
                float gx, gz; float gy = surf(sx, sz, &gx, &gz);
                sy = gy;
                if (!manual) yaw -= dirx * 3.2f; yawvis += (yaw - yawvis) * 0.5f;
                int onramp = fabsf(sz) >= cop_z - 2;
                /* manual: tap UP then DOWN (nose manual: DOWN then UP); a second UP tap arms the boneless.
                 * A full second window, the second direction counts on its press AND while held, and the bottom
                 * of a ramp allows it too, as in the Tony Soprano skater. */
                { int tap = (kd & KEY_UP) ? 1 : (kd & KEY_DOWN) ? -1 : 0; if (man_tap_t) man_tap_t--; if (up2_t) up2_t--;
                  if (tap) {
                      if (tap == 1 && man_tap == 1 && man_tap_t) up2_t = 18;                /* UP, UP: boneless */
                      if (!manual && man_tap_t && man_tap == -tap && spd > 0.008f) manual_start = tap > 0 ? -1 : 1;
                      man_tap = tap; man_tap_t = 60;
                  } else if (!manual && man_tap_t && diry && man_tap == -diry && spd > 0.008f) manual_start = diry > 0 ? -1 : 1;
                  else manual_start = 0; }
                if (manual_start || manual) {
                    if (!manual && spd > 0.008f && manual_start) { manual = manual_start; mbal = 0; mvel = 0; bank_t = 0; man_btn = 0; man_btn_t = 0; manual_t = 0; hold_done = 0;
                        add_row(TT_MANUAL, manual > 0 ? 0 : 1); }
                    if (manual) {
                        mvel += (rand() % 200 - 100) * 0.000006f + mbal * 0.0005f - diry * manual * 0.0011f + dirx * 0.0004f;
                        mvel *= 0.94f; mbal += mvel; if (!diry) mbal *= 0.995f; combo_pts += 2;
                        int fcode = -1;                                    /* the ten flatland rows, one key combo each */
                        if (manual_t < 60) manual_t++;
                        if (manual_t == 60 && !hold_done) { hold_done = 1; add_row(TT_MISC, 20); }   /* HOLD: one second in a manual */
                        if (special >= 100 && seq_t && seq_b == 1 && seq_a == 2 && (kd & KEY_X)) { special = 0; add_trick("1-2-3-4 MANUAL", 800); }   /* UP, DOWN + X */
                        else if ((kd & KEY_B) && (kh & KEY_Y)) fcode = 0;                 /* half cab impossible */
                        else if ((kd & KEY_X) && (kh & KEY_Y)) fcode = 4;                 /* truck stand */
                        else if ((kd & KEY_Y) && (kh & KEY_X)) fcode = 4;
                        else if ((kd & KEY_X) && (kh & KEY_A)) fcode = 5;                 /* switch foot pogo */
                        else if ((kd & KEY_A) && (kh & KEY_X)) fcode = 5;
                        else if ((kd & KEY_L) && (kh & KEY_Y)) fcode = 6;                 /* anticasper */
                        else if ((kd & KEY_L) && (kh & KEY_X)) fcode = 7;                 /* to rail */
                        else if ((kd & KEY_R) && (kh & KEY_Y)) fcode = 8;                 /* finger flip 180 */
                        else if ((kd & KEY_R) && (kh & KEY_X)) fcode = 9;                 /* handflip */
                        else { int mb = (kd & KEY_X) ? 1 : (kd & KEY_A) ? 2 : (kd & KEY_Y) ? 3 : 0;
                            if (mb) { if (mb == man_btn && man_btn_t) fcode = mb == 1 ? 1 : mb == 2 ? 2 : 3;   /* pogo, handstand, casper */
                                man_btn = mb; man_btn_t = 16; } }
                        if (fcode >= 0) { add_row(TT_FLAT, fcode); flat_t = 36; flat_id = fcode; }
                        if (man_btn_t) man_btn_t--;
                        if (fabsf(mbal) > 1.25f) { bail(); }
                    }
                }
                if (!bail_t && manual && (ku & KEY_B)) {                 /* B (ollie) out of a manual; before this the manual could not be left cleanly */
                    manual = 0; bank_t = 45; air = 1; air_t = 0; vy = 0.185f + spd * 0.10f; spin = 0; crouch = 0; yawvis = yaw; board_reset(); ln_air = 1; add_trick("MANUAL OLLIE", 80);
                }
                if (!bail_t) {
                    /* the move book's ground moves: each one is a row with its own name and points */
                    {
                        float sgnz = sz < 0 ? -1.0f : 1.0f;
                        int downbank = onramp && cosf(yaw / DEG) * sgnz < 0;                  /* rolling down the wall */
                        if ((kd & KEY_A) && (kh & KEY_DOWN)) add_row(TT_MISC, 16);            /* AGGRO KICK */
                        if ((kd & KEY_B) && (kh & KEY_LEFT)) add_row(TT_MISC, 6);             /* NOSE PIVOT */
                        if ((kd & KEY_B) && (kh & KEY_RIGHT)) add_row(TT_MISC, 7);            /* PIVOT */
                        if ((kd & KEY_B) && downbank) { if (bank_tap_t) add_row(TT_MISC, 15); else add_row(TT_MISC, 14); bank_tap_t = 20; }   /* ROLL, DOUBLE ROLL */
                        if (onramp && fabsf(fabsf(sz) - cop_z) < 0.8f && (kd & KEY_A)) add_row(TT_MISC, 18);   /* BANK DROP */
                        if ((kd & KEY_Y) && ped_near) add_row(TT_MISC, 22);                   /* PED PROPS */
                        /* WALLRIDE: hold X at the mural wall; LEFT/RIGHT on it is a NATAS SPIN */
                        if (fabsf(sx) > lim_x - 0.9f && spd > 0.07f && (kh & KEY_X)) {
                            if (!wall_done) { wall_done = 1; add_row(TT_MISC, 9); }
                            if (kd & (KEY_LEFT | KEY_RIGHT)) add_row(TT_MISC, 4);
                        } else wall_done = 0;
                    }
                    if (rev_t > 0) {                                     // revert: R just after a landing keeps the combo alive
                        if (kd & KEY_R) { add_row(TT_MISC, 5); bank_t = 30; rev_t = 0; }
                        else rev_t--;
                    }
                    int sliding = (kh & KEY_DOWN) && (kh & KEY_B) && !manual && spd > 0.05f;   /* DOWN + B: powerslide */
                    if (sliding) {
                        if (!slide_t) { add_trick("POWERSLIDE", 40); bank_t = 12; }
                        slide_t = 8; spd -= 0.0016f;                     /* a slide scrubs almost nothing: it links tricks */
                    } else {
                        slide_t = 0;
                        if (kh & KEY_DOWN && !manual) spd -= 0.006f; else if (spd < 0.20f && !onramp) spd += 0.010f;
                        else if (!onramp && spd > 0.20f) spd -= 0.0006f;   /* the speed a pump builds on the wall bleeds off on the flat, but slowly, so a line can carry it into the next ramp */
                    }
                    if (spd < 0) spd = 0;
                    crouch = sliding || ((kh & KEY_B) != 0 && !manual);
                    if (onramp && fabsf(sz) < cop_z) {                /* the transition: the wall no longer eats the run-up */
                        float up = cosf(yaw / DEG) * (sz < 0 ? -1.0f : 1.0f);           /* +1 rolling up a wall */
                        /* The owner: "I don't want my momentum to stay the same or slow down when I go up the
                         * ramps." A plain roll-up keeps the speed it came in with, the pump builds it faster
                         * than before, and the way back down adds more, so a wall-to-wall line keeps earning
                         * bigger airs, the way a pumped halfpipe does. */
                        spd += up > 0 ? 0.0f : 0.0060f;
                        if (up > 0 && crouch) spd += 0.0140f;         /* pump: hold B on the way up, let it out at the lip for height */
                        if (spd > 0.44f) spd = 0.44f;                 /* a pumped wall run carries more speed than a street run */
                    }
                    if (onramp && spd < 0.012f && !manual) { yaw = sz > 0 ? 180 : 0; yawvis = yaw; spd = 0.05f; }   // ran out of speed on the ramp: gravity rolls you back down
                    if (ku & KEY_B && !manual && !air && !(kh & KEY_DOWN)) { bank_t = 0; air = 1; air_t = 0; vy = 0.185f + spd * 0.10f; spin = 0; crouch = 0; yawvis = yaw; board_reset();
                        if (kh & KEY_L) { vy *= 0.93f; add_trick("NOLLIE", 30); }                 /* L: switch / nollie */
                        else if (up2_t) { vy *= 1.06f; add_row(TT_MISC, 0); }                      /* UP, UP, then release B: BONELESS */
                        else if (kh & KEY_UP) { vy *= 0.93f; add_row(TT_MISC, 1); }                 /* UP, then release B: NO COMPLY */
                        else add_trick("OLLIE", 10);
                        /* Pumping a quarter pipe is hold B up the wall and let go. That ollie used to fly like a flat
                         * one, so its air came out lower than rolling off the lip with no ollie at all. A release in
                         * the top of the wall, heading up it, is a vert pop now: it leaves from where the board is and
                         * the wall pulls it back in on the way down. */
                        { float sgz = sz < 0 ? -1.0f : 1.0f, upw = cosf(yaw / DEG) * -sgz;
                          if (sy > 0.6f && fabsf(sz) > cop_z - 1.4f && fabsf(sz) < cop_z && upw > 0.25f) {
                              vert = 1; vturn_done = 0; vz_air = sgz * 0.0015f; still_t = 20;
                          } } }
                    if (kd & KEY_Y && !manual && !air && spd > 0.04f && !(kh & KEY_DOWN)) {      // flat ground flip: pop and flip together
                        air = 1; air_t = 0; vy = 0.171f + spd * 0.09f; spin = 0; crouch = 0; yawvis = yaw; board_reset();
                        { const Trick *ft = flip_trick(dirx, diry, kh, 0);
                          if (ft->axis == 1) bt[2] = ft->deg; else if (ft->axis == 2) bt[1] = ft->deg;
                          else if (ft->axis == 3) { bt[2] = ft->deg; bt[1] = ft->deg / 2; } else if (ft->axis == 4) bt[0] = ft->deg;
                          add_trick(ft->name, ft->pts); snprintf(air_last, sizeof air_last, "%s", ft->name); }
                        flip_n = 1;   /* the pop was the air's first flip: a held Y must not flip again */
                    }
                    if ((kd & KEY_X) && try_grind(kh, dirx, 0)) {}
                    if (!big && fabsf(sx) < 2.0f && fabsf(sz) < 1.4f && spd > 0.08f && gz * (sz < 0 ? -1.0f : 1.0f) < 0 && fabsf(sz) < 0.5f) {  // kicker lip: launch
                        air = 1; air_t = 0; vy = 0.15f + spd * 0.40f; if (vy > 0.26f) vy = 0.26f; spin = 0; yawvis = yaw; board_reset();
                        if (kh & KEY_B) add_row(TT_MISC, 3);                 /* SPINE TRANSFER: over the spine with B held */
                    }
                }
            } else {
                // ----- in the air
                air_t++;
                /* the move book's air moves, checked before the flip and grab keys use the same buttons */
                if (fabsf(sx) > lim_x - 1.3f) {
                    if (kd & KEY_B) { add_row(TT_MISC, 8); if (vy > 0.05f) vy = 0.05f; spd *= 0.7f; }        /* WALLPLANT */
                    else if (kd & KEY_A) { add_row(TT_MISC, 17); if (vy > 0.05f) vy = 0.05f; }               /* FOOTPLANT */
                }
                if (kd & KEY_B) {
                    if (kh & KEY_UP) { int dbl = body_t && body_dir > 0; add_row(TT_MISC, dbl ? 12 : 10); body_dir = 1; body_t = 24; body_ang = 0; }    /* BACKFLIP, DOUBLE */
                    else if (kh & KEY_DOWN) { int dbl = body_t && body_dir < 0; add_row(TT_MISC, dbl ? 13 : 11); body_dir = -1; body_t = 24; body_ang = 0; }   /* FRONT FLIP, DOUBLE */
                }
                int sdir = (kh & KEY_RIGHT) ? 1 : (kh & KEY_LEFT) ? -1 : 0;
                /* The turn starts at the measured Sk8land rate and builds while the pad is held, the way a spin
                 * carries in the Tony Hawk games: 7 degrees a frame off the lip building by half a degree a frame
                 * to a top of 20. A flat ollie then turns about 530 degrees, a 60-frame vert air about 1,000, so
                 * 180, 360, 540, 720 and 900 are all reachable. At a flat 6 / 9 the most an air could do was a
                 * 360. The top rate is held at 20 so a landing still has about three frames of slack to come
                 * round square. */
                if (sdir && spin_acc < (vert ? 7.0f : 9.0f)) spin_acc = vert ? 7.0f : 9.0f;
                if (sdir) { spin_acc += 0.50f; if (spin_acc > 20.0f) spin_acc = 20.0f; }
                float srate = sdir ? spin_acc : 0.0f;
                yaw -= sdir * srate;
                spin += sdir * srate;
                vy -= vert ? 0.0064f : 0.011f; sy += vy;                 /* a vert air hangs longer, so there is time for a flip and a grab */
                if (vert && !vturn_done && vy <= 0) {                     /* the apex: the wall is below the skater again */
                    vturn_done = 1; spd = spd < 0.07f ? 0.07f : spd;
                }
                if (vert && vy < 0) vz_air -= (sz < 0 ? -1.0f : 1.0f) * 0.0010f;   /* falling: the curve of the wall draws the board back in, so it lands on the transition */
                if (vert) { float dy = yaw - yawvis; while (dy > 180) dy -= 360; while (dy < -180) dy += 360; yawvis += dy * 0.2f; }
                else yawvis = yaw;
                if ((kd & KEY_Y) || ((kh & KEY_Y) && flip_n == 0 && air_t > 1)) {   /* a held Y counts for the first flip: hold Y and ollie, as in THPS. Further flips need a fresh press. */
                    if ((kh & KEY_A) && special >= 100) { add_trick("JABRONI DRIVER", 1000); special = 0; special_on = 40; bt[2] += 720; bt[1] += 360; }
                    else if (special >= 100 && seq_t && seq_b == 1 && seq_a == 2) { special = 0; special_on = 40; bt[2] += 720; grab = 1; grab_t = 0; add_trick("DOUBLE KICKFLIP INDY", 1200); }   /* UP, DOWN + Y */
                    else if (flip_n == 0 || air_t > flip_t + 3) {            /* the pad direction picks the flip; Y again inside the window doubles it */
                        /* the move book picks the flip: 16 flips, each with its own board rotation and pose */
                        const Trick *ft = flip_trick(dirx, diry, kh, flip_n > 0 && air_t - flip_t < 24);
                        char nm2[40];
                        if (flip_n > 0 && flip_n < 3 && air_t - flip_t < 24) { flip_n++; sprintf(nm2, "%s %s", flip_n == 2 ? "DOUBLE" : "TRIPLE", ft->name); add_trick(nm2, ft->pts * flip_n); snprintf(air_last, sizeof air_last, "%s", nm2); }
                        else { flip_n = 1; add_trick(ft->name, ft->pts); snprintf(air_last, sizeof air_last, "%s", ft->name); }
                        flip_t = air_t;
                        if (ft->axis == 1) bt[2] += ft->deg;
                        else if (ft->axis == 2) bt[1] += ft->deg;
                        else if (ft->axis == 3) { bt[2] += ft->deg; bt[1] += ft->deg / 2; }
                        else if (ft->axis == 4) bt[0] += ft->deg;
                        if (over_dump && !did_dumpster) { did_dumpster = 1; add_trick("DUMPSTER GAP", 500); }
                    }
                }
                /* A grab starts on a HELD A, not only on a fresh press. A player holds A and ollies, the way THPS
                 * plays, and that used to give no grab at all: the press had already happened on the ground. Every
                 * grab is on its own key now, and INDY is no longer swapped for METHOD in a vert air. */
                if (!grab && (kd & KEY_A) && special >= 100 && seq_t && seq_b == 4 && seq_a == 2) { special = 0; special_on = 40; bt[1] += 900; add_trick("THE 900", 1500); }   /* RIGHT, DOWN + A */
                else                 if (!grab && (kh & KEY_A)) {
                    int dn = dirn(dirx, diry);                          /* the pad direction picks the grab: 9 pad states x L / R, then A twice */
                    int code = dn * 3 + ((kh & KEY_L) ? 1 : (kh & KEY_R) ? 2 : 0);
                    if (atap_t) code = (kh & KEY_DOWN) ? 28 : 27;       /* A twice in the air: the last two grabs */
                    if (code > 28) code = 0;
                    grab = code + 1; grab_t = 0; add_row(TT_GRAB, code);
                    { const Trick *gt = trick_nth(TT_GRAB, code); if (gt) snprintf(air_last, sizeof air_last, "%s", gt->name); }   /* a spin made with it is named 540 INDY */
                }
                if (kd & KEY_A) atap_t = 16; else if (atap_t) atap_t--;
                if (grab) { grab_t++; if (kh & KEY_A) combo_pts += 3; else grab = 0; }
                if (special_on) special_on--;
                if (still_t) still_t--;                                 /* let go of the coping after a drop-in, or holding X sticks you to it */
                /* X held, not only pressed: the board locks onto a rail or the coping as it comes past on the way down,
                 * so a flip or a grab can end in a grind and the combo carries on, the way THPS links tricks. */
                if ((kh & KEY_X) && try_grind(kh, dirx, 1)) {}
                if (grind < 0 && !still_t) cope_catch(kh);
                float gx, gz; float gy = surf(sx, sz, &gx, &gz);
                if (grind < 0 && sy <= gy && vy < 0) {          /* the frame the board reaches the floor: a rail under it
                                                                 * takes the landing first, otherwise it is a landing */
                    if (!((kh & KEY_X) && try_grind(kh, dirx, 1))) { sy = gy; land(); }
                }
            }
            if (grind < 0 && !bail_t) {
                float fx = sinf(yaw / DEG), fz = cosf(yaw / DEG);
                if (air) { fx = sinf((yaw - spin) / DEG); fz = cosf((yaw - spin) / DEG); }
                float nx = sx + fx * spd, nz = sz + fz * spd;
                if (air && vert) {
                    nx = sx + fx * spd * 0.22f; nz = sz + vz_air;
                    if (vy < 0 && fabsf(nz) < cop_z - 0.35f) { nz = sz < 0 ? -(cop_z - 0.35f) : cop_z - 0.35f; vz_air = 0; }   /* the ramp catches the board 0.35 m inside the lip, close enough for a held X to take the coping; never onto the flat */
                }
                over_dump = !big && air && sy > 1.0f && nx > 6.8f && nx < 9.2f && nz > -5.8f && nz < -4.2f;
#define IN_DUMP(x, z, m) ((x) > 6.75f - (m) && (x) < 9.25f + (m) && (z) > -5.85f - (m) && (z) < -4.15f + (m))
                if (!big && !over_dump && IN_DUMP(nx, nz, 0.25f) && sy < 1.1f) {                       /* a solid block: slide along it and get pushed clear, never stop dead against it */
                    if (!IN_DUMP(nx, sz, 0.25f)) { nz = sz; spd *= 0.9f; }
                    else if (!IN_DUMP(sx, nz, 0.25f)) { nx = sx; spd *= 0.9f; }
                    else { nx = sx; nz = sz; if (!air && spd > 0.16f) bail(); else spd *= 0.4f; yaw += (dirx < 0 ? -7 : 7); yawvis = yaw; }
                    if (fabsf(nx - sx) + fabsf(nz - sz) < 0.5f * spd) { yaw += (dirx < 0 ? -6 : 6); yawvis = yaw; spd *= 0.85f; }
                    for (int k = 0; k < 24 && IN_DUMP(nx, nz, 0.25f); k++) { float ex = nx - 8.0f, ez = nz + 5.0f, l = sqrtf(ex * ex + ez * ez); if (l < 0.01f) { ex = 1; ez = 0; l = 1; } nx += ex / l * 0.12f; nz += ez / l * 0.12f; }
                }
                if (nx < -lim_x || nx > lim_x) {                         // the level wall: stop at it and keep the heading
                    /* This used to mirror the heading (yaw = -yaw) in the same frame, so touching the side wall turned
                     * the board round 180 degrees and rolled him back at the middle of the park at 60% speed. That is
                     * the owner's "bounce you towards the center of the level": the heading now stays until he steers. */
                    nx = nx < 0 ? -lim_x : lim_x;
                    spd *= 0.9f;
                }
                if (fabsf(nz) >= cop_z) {                                           // the coping: ride the lip, ollie over it, or drop in off the deck
                    int sg = nz > 0 ? 1 : -1;
                    /* under the lip the plywood stops a flat ollie; a vert air comes off this wall and must not be cut down
                     * here (it used to lose half its rise on the first air frame, which is the other half of the bounce) */
                    if (air) { if (!vert && fabsf(nz) > fabsf(sz) && sy <= 2.28f) { nz = sz; if (vy > 0) vy *= 0.5f; } }
                    else if (sy > 2.15f && spd > 0.05f) {                        /* on the deck, rolling in: drop down the transition, no launch */
                        air = 1; air_t = 0; vert = 0; vy = 0; spin = 0; yaw = sz > 0 ? 180.0f : 0.0f; yawvis = yaw; nz = sg * (cop_z - 0.05f); board_reset();
                    }
                                            else if (spd > 0.05f) {                                     /* up the transition and off the lip: a vert air that comes back down the same wall */
                        /* The board's own speed becomes the rise. The old launch multiplied the run-up by 1.3 and capped it
                         * at 0.31, so a plain run-up already threw the skater six metres up a two metre ramp. Now a plain
                         * run-up gives about 0.6 m of air over the coping and a pumped one about 1.6 m. The board leaves
                         * from where it is; it is not lifted to the deck. */
                        air = 1; air_t = 0; vert = 1; vturn_done = 0;
                        /* the height comes from the speed still on the board at the coping, the way a THPS quarter pipe pays for a
                         * big air; the old line added a fixed 0.050 on top, so a crawl and a fast run gave the same little pop */
                        vy = spd * 0.80f; if (vy > 0.19f) vy = 0.19f;   /* the lift stays where it was tuned: the extra speed of a pumped
                                                                        * line is kept on the board and across the flat, not thrown into a taller
                                                                        * air that lands past the ramp */
                        if (sy < 2.2f) sy = 2.2f;                       /* leave at the coping, not from a point down the wall */
                        spin = 0; yawvis = yaw;
                        vz_air = sg * 0.0015f; nz = sg * (cop_z - 0.1f);   /* the wall is vertical at the lip: the board goes almost straight up */ spd *= 0.95f; board_reset();   /* no coping catch on this frame: the air has to happen first */
                    }
                    else { nz = sg * (cop_z - 0.1f); spd = 0; }                /* no run-up: roll over the lip onto the deck */
                }
                sx = nx; sz = nz;
                if (vert && !air) vert = 0;
                if (air && vert && sy > 0 && fabsf(sz) < cop_z - 2) vert = 0;
            }
        }
        park_bounds();                                                     /* every state: never end a frame in the mural wall */
        if (grind >= 0) { g_last = grind; g_left = 24; } else if (g_left) g_left--;
        for (int i = 0; i < pk_n; i++) if (!((pk_got >> i) & 1)) {          /* Marlboro Reds and Monster cans */
            float dx = PKC[i][0] - sx, dy = PKC[i][1] - (sy + 0.9f), dz = PKC[i][2] - sz;
            if (dx * dx + dy * dy + dz * dz < 1.6f) {
                pk_got |= 1u << i; pk_count++;
                score += i < 3 ? 300 : 250; sfx(SFX_TRICK);
                if (pk_count == pk_n) { score += 2000; say("SMOKES AND ENERGY: ALL SIX!"); }
                else { char b[40]; sprintf(b, "%s  %d/6", i < 3 ? "MARLBORO REDS" : "MONSTER", pk_count); say(b); }
            }
        }
        for (int i = 0; i < 7; i++) if (!((letters >> i) & 1)) {
            float dx = LET[i][0] - sx, dy = LET[i][1] - (sy + 0.9f), dz = LET[i][2] - sz;
            if (dx * dx + dy * dy + dz * dz < 2.4f) { letters |= 1 << i; score += 250; if (letters == 127) { score += 5000; say("J-A-B-R-O-N-I!"); } }   /* a letter is a 0.5 m box: give it a reachable radius */
        }
        {   /* a pedestrian walks across the flat: Y near him is props, a hit knocks him down */
            if (!ped_down_t) { ped_x = 6.0f * sinf(frame * 0.0040f); ped_z = 3.0f + 3.0f * sinf(frame * 0.0031f + 1.0f); }
            else ped_down_t--;
            float pdx = ped_x - sx, pdz = ped_z - sz;
            ped_near = (pdx * pdx + pdz * pdz < 2.6f) && sy < 1.2f;
            if (ped_near && !air && !ped_down_t && spd > 0.06f) { ped_down_t = 90; add_row(TT_MISC, 23); }
        }
        skate_draw();
        swiWaitForVBlank();
        if ((frame % 6) == 0) skate_hud();
    }
    bank();
    // results
    for (int y = 40; y < 150; y++) fill_rect(fb, 20, y, 236, y + 1, RGB15(2, 2, 5));
    fill_rect(fb, 20, 40, 236, 42, RGB15(8, 28, 12));
    char b[48];
    draw_text_c(fb, font_big_bin, 128, 48, "RUN OVER", RGB15(31, 31, 31));
    sprintf(b, "FINAL SCORE  %d", score); draw_text_c(fb, font_big_bin, 128, 70, b, RGB15(31, 27, 8));
    draw_text_c(fb, font_ui_bin, 128, 94, score >= 60000 ? "SICK SCORE! Joe is speechless." : score >= 30000 ? "PRO SCORE. Joe nods slowly." : score >= 10000 ? "HIGH SCORE. Joe says: not bad." : "Joe says: you call that a run?", RGB15(31, 31, 31));
    int cash = score / 2000; money += cash;
    sprintf(b, "Joe bets on your runs: +$%d", cash); draw_text_c(fb, font_ui_bin, 128, 110, b, RGB15(12, 31, 14));
    draw_text_c(fb, font_ui_bin, 128, 130, "PRESS A", RGB15(20, 21, 27));
    for (int i = 0; i < 30; i++) { skate_draw(); swiWaitForVBlank(); }
    while (1) { input_scan(); if (keys_down() & (KEY_A | KEY_START | KEY_TOUCH)) break; frame++; skate_draw(); swiWaitForVBlank(); }
    if (prev_bgm >= 0) bgm_start(prev_bgm); else bgm_stop();
}

// ================================================================ Joe's room
static const u32 *dl_room;
static void build_room(void)
{
    rec_begin();
    poly(31, 0);
    BIND(0);
    box(-4, -0.05f, -3, 4, 0, 3, 120, 96, 70);                                  // wood floor
    box(-4, 0, -3.2f, 4, 3, -3, 150, 150, 160); box(-4.2f, 0, -3, -4, 3, 3, 136, 136, 148); box(4, 0, -3, 4.2f, 3, 3, 136, 136, 148);
    box(-3.8f, 0, -2.9f, -1.6f, 0.5f, -0.9f, 60, 60, 90); box(-3.8f, 0.5f, -2.9f, -1.6f, 0.65f, -0.9f, 40, 40, 44);   // unmade bed
    box(-3.7f, 0.65f, -2.8f, -2.9f, 0.8f, -2.2f, 220, 220, 220);
    box(-1.0f, 1.2f, -2.99f, 0.6f, 2.5f, -2.96f, 60, 84, 50);                   // Hounds poster
    box(-0.8f, 1.9f, -2.95f, 0.4f, 2.3f, -2.94f, 220, 200, 90); box(-0.5f, 1.35f, -2.95f, 0.1f, 1.8f, -2.94f, 120, 220, 120);
    box(1.2f, 1.4f, -2.99f, 2.4f, 2.4f, -2.96f, 20, 20, 24); box(1.4f, 1.6f, -2.95f, 2.2f, 2.2f, -2.94f, 200, 60, 160);   // skate poster
    box(2.2f, 0, 0.2f, 3.6f, 0.5f, 1.4f, 50, 44, 40); box(2.3f, 0.5f, 0.3f, 3.5f, 1.4f, 0.5f, 24, 24, 28);             // TV on a crate
    box(2.4f, 0.6f, 0.5f, 3.4f, 1.3f, 0.52f, 90, 200, 240);
    box(1.5f, 0, 1.0f, 1.9f, 0.3f, 1.4f, 96, 80, 150); box(1.55f, 0.3f, 1.05f, 1.85f, 0.32f, 1.35f, 60, 50, 100);    // the console on the floor
    box(1.2f, 0, 1.6f, 1.4f, 0.06f, 1.8f, 80, 80, 90);                          // controller
    box(-0.5f, 0, 1.8f, 0.9f, 0.08f, 2.1f, 200, 60, 160);                       // skateboard
    for (int i = 0; i < 5; i++) box(-3.2f + i * 0.7f, 0, 1.2f + (i & 1) * 0.6f, -2.9f + i * 0.7f, 0.3f, 1.5f + (i & 1) * 0.6f, 200 - i * 20, 40 + i * 30, 40);   // cans and clutter
    dl_room = rec_end();
}

void house_run(u16 *subfb, int player)
{
    fb = subfb;
    if (!dl_room) build_room();
    const Look *me = cast_look(player), *joe = cast_look(C_JOE);
    float px = 0, pz = 2.4f, pyaw = 180, walk = 0, speed = 0;
    int talk = 0, redraw = 1, joe_home = player != C_JOE;
    static const char *L[4] = { "", "Door was open? ...I locked that. Somebody unlocked it.", "Whatever. You want a turn on Jabroni Hawk? Controller's on the floor.",
                                "Beat ten thousand and I'll believe you're not a plant." };
    glClearColor(3, 3, 5, 31);
    while (1) {
        frame++;
        input_scan();
        u32 kd = keys_down(), kh = keys_held();
        float dx = 0, dz = 0;
        if (!talk) { if (kh & KEY_LEFT) dx -= 1; if (kh & KEY_RIGHT) dx += 1; if (kh & KEY_UP) dz -= 1; if (kh & KEY_DOWN) dz += 1; }
        speed = 0;
        if (dx || dz) {
            float l = sqrtf(dx * dx + dz * dz), nx = px + dx / l * 0.04f, nz = pz + dz / l * 0.04f;
            int ok = nx > -3.7f && nx < 3.7f && nz > -2.6f && nz < 2.9f && !(nx < -1.4f && nz < -0.7f) && !(nx > 2.0f && nz > 0 && nz < 1.6f);
            if (ok) { px = nx; pz = nz; }
            float ty = atan2f(dx, dz) * 57.3f, dd = ty - pyaw; while (dd > 180) dd -= 360; while (dd < -180) dd += 360;
            pyaw += dd * 0.3f; speed = 0.04f; walk += 0.2f;
        }
        if (pz > 2.85f && dz > 0) break;
        int near_con = (px - 1.5f) * (px - 1.5f) + (pz - 1.6f) * (pz - 1.6f) < 1.2f;
        int near_joe = joe_home && (px - 0.6f) * (px - 0.6f) + (pz - 0.6f) * (pz - 0.6f) < 1.6f && !near_con;
        if (kd & KEY_A) {
            if (talk) talk = (talk + 1) % 4;
            else if (near_con) { jabroni_hawk(fb, joe_home ? player : C_JOE); glClearColor(3, 3, 5, 31); }
            else if (near_joe) talk = 1;
            redraw = 1;
        }
        if (kd & KEY_START) break;
        if (redraw || (frame & 15) == 0) {
            redraw = 0;
            u16 *real = fb; fb = ui_back;
            for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(3 + y / 40, 3 + y / 60, 5 + y / 30));
            fill_rect(fb, 0, 0, 256, 24, RGB15(6, 6, 10)); fill_rect(fb, 0, 24, 256, 26, RGB15(8, 28, 12));
            draw_text_c(fb, font_big_bin, 128, 4, "JOE'S HOUSE", RGB15(31, 31, 31));
            char b[40]; sprintf(b, "CASH  $%d", money); draw_text(fb, font_ui_bin, 8, 32, b, RGB15(31, 27, 8));
            if (talk) {
                fill_rect(fb, 4, 100, 252, 166, RGB15(1, 1, 3)); fill_rect(fb, 4, 100, 252, 101, RGB15(8, 28, 12));
                const u16 *pp = cast_portrait(C_JOE);
                for (int y = 0; y < 46; y++) for (int x = 0; x < 46; x++) fb[(108 + y) * 256 + 10 + x] = pp[y * 46 + x] | BIT(15);
                draw_text(fb, font_big_bin, 62, 104, "JOE", RGB15(31, 26, 8));
                const char *s = L[talk]; char l1[48] = "", l2[48] = ""; int n = strlen(s), cut = n;
                if (n > 30) { cut = 30; while (cut > 0 && s[cut] != ' ') cut--; }
                memcpy(l1, s, cut); l1[cut] = 0; if (cut < n) strcpy(l2, s + cut + 1);
                draw_text(fb, font_ui_bin, 62, 126, l1, RGB15(31, 31, 31)); draw_text(fb, font_ui_bin, 62, 140, l2, RGB15(31, 31, 31));
            } else if (near_con) {
                fill_rect(fb, 4, 100, 252, 166, RGB15(1, 1, 3)); fill_rect(fb, 4, 100, 252, 101, RGB15(8, 28, 12));
                draw_text(fb, font_big_bin, 10, 104, "JABRONI HAWK GO SKATER PRO", RGB15(31, 26, 8));
                draw_text(fb, font_ui_bin, 10, 128, "The console on Joe's floor. A: sit down and play.", RGB15(31, 31, 31));
            } else if (near_joe) draw_text(fb, font_ui_bin, 8, 140, "A: TALK TO JOE", RGB15(31, 31, 31));
            fill_rect(fb, 0, 170, 256, 192, RGB15(2, 2, 4)); fill_rect(fb, 0, 170, 256, 171, RGB15(8, 28, 12));
            draw_text(fb, font_ui_bin, 6, 175, "A: PLAY / TALK    WALK DOWN TO LEAVE", RGB15(22, 22, 28));
            fb = real; ui_flip(fb);
        }
        if (dx || dz) redraw = (frame & 7) == 0;
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        gluLookAt(px * 0.5f * SC, 3.6f * SC, (pz * 0.4f + 5.4f) * SC, px * 0.5f * SC, 1.0f * SC, (pz * 0.4f - 0.6f) * SC, 0, 1, 0);
        glCallList(dl_room);
        lights_on();
        Pose p; memset(&p, 0, sizeof p);
        float s = sinf(walk), amp = speed > 0 ? 1.0f : 0;
        p.hip[0] = 24 * s * amp; p.hip[1] = -24 * s * amp; p.kn[0] = (s < 0 ? -s * 34 : 4) * amp + 3; p.kn[1] = (s > 0 ? s * 34 : 4) * amp + 3;
        p.sh[0] = 8 - 22 * s * amp; p.sh[1] = 8 + 22 * s * amp; p.roll[0] = p.roll[1] = 10; p.el[0] = p.el[1] = 14; p.py = -MAT_Y;
        draw_wrestler(me, px, pz, pyaw, &p, 2);
        if (joe_home) {                                                         // Joe, cross-legged in front of the TV
            Pose j; memset(&j, 0, sizeof j);
            j.py = -MAT_Y - 0.86f; j.hip[0] = 85; j.hip[1] = 80; j.hroll[0] = j.hroll[1] = 35; j.kn[0] = j.kn[1] = 110; j.torso = 14;
            j.sh[0] = j.sh[1] = 35; j.el[0] = j.el[1] = 80; j.roll[0] = j.roll[1] = 4; j.head = sinf(frame * 0.05f) * 4 - 6;
            draw_wrestler(joe, 0.9f, 0.9f, talk ? atan2f(px - 0.9f, pz - 0.9f) * 57.3f : 80, &j, 3);
        }
        glFlush(0);
        swiWaitForVBlank();
    }
    glClearColor(12, 16, 26, 31);
}

#ifdef SKATE_TEST
void skate_test(u16 *subfb)
{
    fb = subfb;
#ifdef SKATE_TEST_BIG
    big = 1;
#else
    big = 0;
#endif
    skate_run(cast_look(C_JOE));
}
#endif

/* The menu's JABRONI HAWK entry: straight into the skater on Joe's floor, with no room walk in between.
 * Finishing Joe's story opens a second, bigger level, and the level menu with it. */
void jabroni_hawk(u16 *subfb, int player)
{
    fb = subfb;
    if (!unlocks[UN_JOE]) {
        big = 0;
        skate_run(cast_look(player));
        glClearColor(4, 4, 8, 31);
        return;
    }
    static const char *NAME[2] = { "JOE'S FLOOR", "THE WAREHOUSE" };
    static const char *DESC[2] = { "THE ORIGINAL PARK. RAILS, LEDGES, TWO QUARTER PIPES.",
                                   "BIGGER THAN THE FLOOR. THE ICW RING IS IN THE MIDDLE." };
    int sel = 0, dirty = 1, go = -1;
    while (go < 0) {
        if (dirty) {
            dirty = 0;
            u16 *s = ui_back;
            for (int y = 0; y < 192; y++) fill_rect(s, 0, y, 256, y + 1, RGB15(3 + y / 40, 3 + y / 60, 6 + y / 26));
            fill_rect(s, 0, 0, 256, 28, RGB15(16, 6, 30)); fill_rect(s, 0, 28, 256, 30, RGB15(8, 28, 12));
            draw_text_c(s, font_big_bin, 128, 4, "JABRONI HAWK", RGB15(31, 31, 31));
            draw_text_c(s, font_ui_bin, 128, 18, "GO SKATER PRO  -  SELECT A LEVEL", RGB15(20, 26, 22));
            for (int i = 0; i < 2; i++) {
                int y0 = 44 + i * 58;
                u16 bg = i == sel ? RGB15(28, 20, 4) : RGB15(9, 9, 16), ed = i == sel ? RGB15(31, 27, 10) : RGB15(18, 19, 28);
                fill_rect(s, 6, y0, 250, y0 + 50, ed); fill_rect(s, 7, y0 + 1, 249, y0 + 49, bg);
                draw_text(s, font_big_bin, 16, y0 + 6, NAME[i], RGB15(31, 31, 31));
                draw_text_fit(s, font_ui_bin, 128, y0 + 26, DESC[i], RGB15(22, 26, 24), 236);
            }
            draw_text_c(s, font_ui_bin, 128, 168, "UP/DOWN + A  OR TAP", RGB15(20, 21, 27));
            draw_text_c(s, font_ui_bin, 128, 180, "UNLOCKED BY FINISHING JOE'S STORY", RGB15(14, 30, 16));
            ui_flip(subfb);
        }
        frame++;
        input_scan();
        u32 kd = keys_down();
        if (kd & KEY_B) { glClearColor(4, 4, 8, 31); return; }
        if (kd & KEY_UP) { sel = 0; dirty = 1; }
        if (kd & KEY_DOWN) { sel = 1; dirty = 1; }
        if (kd & KEY_A) go = sel;
        if (kd & KEY_TOUCH) {
            touchPosition tp; touch_get(&tp);
            for (int i = 0; i < 2; i++) if (tp.py >= 44 + i * 58 && tp.py < 94 + i * 58 && tp.px >= 6 && tp.px < 250) {
                if (sel == i) go = i; else { sel = i; dirty = 1; }
            }
        }
        swiWaitForVBlank();
    }
    big = go;
    skate_run(cast_look(player));
    glClearColor(4, 4, 8, 31);
}
