// NOTAREAL Game Studio - N64 3D skating engine.
//
// Third-person park skating with a real 3D skater, built on libdragon. The park, skater, goals, physics numbers
// and the four-level campaign all come from the game data block (SKCF / SKPK / SKLV / SKCH) that kit/nrkit.js
// NR.buildDSSkate() writes, so the studio's skate park builder and skater editor drive this ROM exactly as they
// drive the DS one.
//
// Rendering is a software rasteriser (no RDP microcode): boxes are projected with floats into a 160x96 buffer,
// flat shaded and drawn back to front, then doubled to 320x192 with a 48-line HUD underneath. It is the same
// approach engine/w3soft uses for the N64, kept compact so the park stays fast on hardware.
#include <stdint.h>
#include <string.h>
#include <stdio.h>

typedef uint8_t u8; typedef int16_t s16; typedef uint16_t u16; typedef uint32_t u32;
#define BIT(n) (1u << (n))
#define RGB15(r, g, b) ((u16)((r) | ((g) << 5) | ((b) << 10)))

/* platform layer (n64/hal_n64.c) */
void h_present(const u16 *fb);          // 320x240 RGB555, waits for vblank
unsigned h_keys(void);                  // KEY_* bits held
void h_blip(int hz, int ch);            // short square beep
void h_shot(int big);
void h_save_read(void *p, int n);       // career save (N64: EEPROM 4k; tests: no-ops)
void h_save_write(const void *p, int n);                   // noise burst

extern const unsigned char nr_gamedata[];

#define KEY_UP 1
#define KEY_DOWN 2
#define KEY_LEFT 4
#define KEY_RIGHT 8
#define KEY_L 16
#define KEY_R 32
#define KEY_A 64
#define KEY_B 128
#define KEY_X 256
#define KEY_Y 512
#define KEY_SELECT 1024
#define KEY_START 2048
#define KEY_DUP 4096               /* D-pad only: the stick also sets KEY_UP, and a manual must not fire when the stick pumps */
#define KEY_DDOWN 8192

#define DEG 57.2958f

/* ---- maths without libm (the same cheap versions the other software renderer uses) */
static float nr_fabs(float x) { return x < 0 ? -x : x; }
static float nr_sin(float x)
{
    const float TP = 6.2831853f, PI = 3.14159265f; x -= TP * (float)(int)(x / TP); if (x > PI) x -= TP; if (x < -PI) x += TP;
    float y = 1.27323954f * x - 0.405284735f * x * nr_fabs(x); return 0.225f * (y * nr_fabs(y) - y) + y;
}
static float nr_cos(float x) { return nr_sin(x + 1.57079633f); }
static float nr_sqrt(float x)
{
    if (x <= 0) return 0; union { float f; u32 i; } u; u.f = x; u.i = 0x5f3759dfu - (u.i >> 1); float y = u.f;
    y = y * (1.5f - 0.5f * x * y * y); y = y * (1.5f - 0.5f * x * y * y); y = y * (1.5f - 0.5f * x * y * y); return x * y;
}
static float nr_atan2(float y, float x)
{
    float ax = nr_fabs(x), ay = nr_fabs(y), mx = ax > ay ? ax : ay, mn = ax > ay ? ay : ax; if (mx == 0) return 0;
    float a = mn / mx, s = a * a, r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;
    if (ay > ax) r = 1.57079637f - r; if (x < 0) r = 3.14159274f - r; if (y < 0) r = -r; return r;
}
static float nr_fmod(float x, float y) { return y ? x - y * (float)(int)(x / y) : 0; }
#define sinf nr_sin
#define cosf nr_cos
#define sqrtf nr_sqrt
#define atan2f nr_atan2
#define fabsf nr_fabs
#define fmodf nr_fmod

/* ---- park data (the same shapes engine/skate3d reads out of SKCF / SKPK) */
static float AX = 18.2f, AZ = 16.2f;                     /* arena half extents: the slab runs +-AX by +-AZ metres */
typedef struct { float x0, z0, x1, z1, h; int kind; } Rail;       // kind 0 rail, 1 ledge, 2 coping
typedef struct { float x, z, hw, hd, h; int kind; } Ramp;         // kind 0 spine / kicker, 1 funbox
typedef struct { float x0, z0, x1, z1, h; } Obst;                 // solid block to jump over
typedef struct { int type, val; const char *text; } Goal;         // 0 score, 1 letters, 2 obstacle, 3 combo, 4 grind, 5 manual, 6 spin
typedef struct { const char *name; u8 sky0[3], sky1[3], slab[3], walls[3], deck[3]; float qh; int nrail; Rail rail[8]; int nramp; Ramp ramp[4]; int nobs; Obst obs[2]; float let[7][3]; float sx, sz, yaw; Goal goal[3]; float ax, az; } Park;
static const Park PARKS[3] = {
    { "PLAZA", { 150, 196, 240 }, { 60, 110, 210 }, { 150, 150, 154 }, { 150, 150, 160 }, { 110, 90, 60 }, 2.2f,
      5, { { -12, -6, -2, -6, 0.7f, 0 }, { 4, 6, 14, 6, 0.7f, 0 }, { -15, 2, -15, 10, 0.9f, 0 }, { -7, 7.85f, -5, 7.85f, 0.5f, 1 }, { 5, 7.85f, 7, 7.85f, 0.5f, 1 } },
      1, { { 0, 0, 2.0f, 1.4f, 0.7f, 0 } }, 1, { { 7, -5.6f, 9, -4.4f, 1.2f } },
      { { -7, 1.6f, -6 }, { 0, 2.6f, 0 }, { 9, 1.6f, 6 }, { -15, 2.0f, 6 }, { 8, 2.4f, -5 }, { 0, 4.5f, 13 }, { 0, 4.5f, -13 } }, 3.5f, 3, 180,
      { { 0, 10000, "SCORE 10,000" }, { 2, 0, "KICKFLIP THE DUMPSTER" }, { 1, 0, "COLLECT ALL 7 LETTERS" } } },
    { "BOWL", { 250, 170, 120 }, { 90, 70, 150 }, { 176, 166, 150 }, { 190, 150, 120 }, { 90, 80, 70 }, 3.2f,
      3, { { -10, -5, -2, -5, 0.8f, 0 }, { 3, 5, 11, 5, 0.8f, 0 }, { 14, -4, 14, 4, 1.0f, 0 } },
      3, { { 0, 0, 3.0f, 2.6f, 1.0f, 1 }, { -9, 5, 2.0f, 1.4f, 0.7f, 0 }, { 9, -5, 2.0f, 1.4f, 0.7f, 0 } }, 1, { { -8, -9.4f, -6, -8.2f, 1.0f } },
      { { -9, 1.6f, 5 }, { 0, 2.2f, 0 }, { 9, 1.6f, -5 }, { -14, 2.4f, 0 }, { 14, 2.4f, 0 }, { 0, 5.0f, 13 }, { 0, 5.0f, -13 } }, -3.5f, 8, 180,
      { { 0, 15000, "SCORE 15,000" }, { 3, 6, "COMBO OF 6 TRICKS" }, { 6, 4, "LAND A 720 SPIN" } } },
    { "STREET", { 170, 180, 200 }, { 80, 96, 140 }, { 128, 128, 132 }, { 120, 112, 108 }, { 70, 70, 76 }, 0.0f,
      6, { { -14, -8, -4, -8, 0.7f, 0 }, { 2, -8, 12, -8, 0.5f, 1 }, { -12, 6, -2, 6, 0.9f, 0 }, { 4, 6, 14, 6, 0.5f, 1 }, { 15, -4, 15, 6, 0.7f, 0 }, { -6, 0, 6, 0, 0.5f, 1 } },
      2, { { 0, 10, 3.0f, 2.0f, 0.9f, 1 }, { -8, -2, 2.0f, 1.4f, 0.7f, 0 } }, 2, { { -3, -12.4f, 3, -11.2f, 1.5f }, { 8, 1.8f, 10, 3.2f, 1.1f } },
      { { -12, 1.6f, -8 }, { -9, 1.6f, 6 }, { 0, 2.0f, 0 }, { 14, 1.6f, -6 }, { 0, 2.6f, 10 }, { -14, 1.8f, 12 }, { 10, 2.6f, -2 } }, 0, -4, 0,
      { { 0, 12000, "SCORE 12,000" }, { 4, 140, "GRIND 2+ SECONDS" }, { 5, 180, "MANUAL 3 SECONDS" } } } };
static const Park *PK = &PARKS[0];

/* custom park from the shared level builder ('SKPK' section, written by kit/nrkit.js buildDSSkate) */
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
    dst->ax = p[222] * 0.5f; dst->az = p[223] * 0.5f;     /* arena half extents, m x2; 0 keeps the old 36 x 32 m slab */
    #undef S16
}
static unsigned rd32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned)p[3] << 24; }
/* the little-endian section table at the start of the game data block */
static const u8 *sec_find(const char *id, unsigned *size)
{
    const u8 *g = nr_gamedata; unsigned used = rd32(g + 12), count = rd32(g + 16);
    if (!used || memcmp(g, "NRGDATA1", 8) || count > 256) return 0;
    for (unsigned i = 0; i < count; i++) { const u8 *s = g + 20 + i * 12; if (!memcmp(s, id, 4)) { unsigned o = rd32(s + 4); *size = rd32(s + 8); return g + o; } }
    return 0;
}
static void load_custom_park(int base)
{
    unsigned n; const u8 *p = sec_find("SKPK", &n); have_custom = 0;
    if (!p || n < 222 || !p[0]) return;
    park_from_blob(&CUSTOM, p, base); have_custom = 1;
}
/* the four-level campaign: SKLV holds a 4-byte header and up to four 336-byte records. A record is
 * title[24], seconds u16, score goal u16, the same 224-byte park blob as SKPK, then three goals:
 * type u8 at 252, value u16 at 255, text[24] at 261. */
#define LV_REC 336
static unsigned char CAMP[4][LV_REC]; static int CAMP_N, CAMP_I;
static int camp_u16(const unsigned char *p, int o) { return p[o] | (p[o + 1] << 8); }
static void load_campaign(void)
{
    unsigned n; const u8 *p = sec_find("SKLV", &n); CAMP_N = CAMP_I = 0;
    if (!p || n < 4) return;
    int c = p[0] > 4 ? 4 : p[0]; if ((unsigned)(4 + c * LV_REC) > n) return;
    for (int k = 0; k < c; k++) memcpy(CAMP[k], p + 4 + k * LV_REC, LV_REC);
    CAMP_N = c;
}
/* ---- career (Glorified Crew): best score and goals per level, unlocked levels, chosen skater, ending flag; one EEPROM record with a checksum ---- */
static struct __attribute__((packed)) { unsigned magic; unsigned hi[4]; unsigned char goals[4], skater, ending, crc; } CAR;
static int skater_sel, car_saved_ok;
static unsigned char car_crc(void) { const unsigned char *q = (const unsigned char *)&CAR; unsigned char c = 7; for (unsigned i = 4; i < sizeof CAR - 1; i++) c = (unsigned char)(c * 31 + q[i]); return c; }
static void car_load(void) { h_save_read(&CAR, sizeof CAR); if (CAR.magic != 0x534B3634u || CAR.crc != car_crc() || CAR.skater > 4) { memset(&CAR, 0, sizeof CAR); CAR.magic = 0x534B3634u; CAR.crc = car_crc(); } skater_sel = CAR.skater; }
static void car_save(void) { CAR.skater = (unsigned char)skater_sel; CAR.crc = car_crc(); h_save_write(&CAR, sizeof CAR); }
static int car_unlocked(void) { int n = 1; for (int i = 0; i < 3; i++) if (CAR.goals[i] & 7) n = i + 2; else break; return n; }
static int car_all_clear(void) { for (int i = 0; i < 4; i++) if (!(CAR.goals[i] & 7)) return 0; return 1; }
static Rail rl[10]; static int nrl;
// game config (SKCF section); the defaults give the plaza with the stock skater
static struct { int park, seconds, goal; float cap, pop, grav; int sex, skin, hair, hairc, eyes, beard, top, pants, boots; float height, build; u16 deck; float push_pow, push_rate, spin_speed, air_ctl, trick_speed, land_win, balance, turn_rate, tuck, pump, spin_vert, spin_build, spin_max, land_base, land_air, lip_launch, hang, bail_frames; char title[32]; } CF = { 0, 120, 0, 0.17f, 0.171f, 0.011f, 0, 2, 0, 1, 1, 0, 1, 2, 4, 1.0f, 1.0f, 0, 1.0f, 14.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 3.2f, 1.0f, 0.0025f, 7.0f, 0.0f, 7.0f, 72.0f, 0.0f, 0.9f, 0.0f, 60.0f, "SKATE SESSION" };
static void select_level(int i)
{
    const unsigned char *p = CAMP[i];
    memcpy(CF.title, p, 24); CF.title[24] = 0; if (!CF.title[0]) strcpy(CF.title, "SKATE SESSION");
    CF.seconds = camp_u16(p, 24); if (!CF.seconds) CF.seconds = 120;
    CF.goal = camp_u16(p, 26);
    park_from_blob(&CUSTOM, p + 28, CF.park); CUSTOM.name = (const char *)p;
    for (int k = 0; k < 3; k++) { CUSTOM.goal[k].type = p[252 + k]; CUSTOM.goal[k].val = camp_u16(p, 255 + 2 * k); CUSTOM.goal[k].text = (const char *)(p + 261 + 24 * k); }
    have_custom = 1;
}
// combo coach (SKCH section): seven move cards written by the studio's coach editor.
typedef struct { char name[16], combo[16], hint[16]; } Coach;
static Coach COACH[7] = {
    { "OLLIE", "HOLD A, RELEASE", "HOLD A, RELEASE" },
    { "KICKFLIP", "IN AIR, B", "PRESS B IN AIR" },
    { "GRAB", "AIR: C-UP", "HOLD C-UP IN AIR" },
    { "GRIND", "BY A RAIL: Z", "PRESS Z BY RAIL" },
    { "MANUAL", "GROUND: C-DOWN", "C-DOWN + UP/DOWN" },
    { "SPIN", "AIR: LEFT/RIGHT", "AIR: LEFT/RIGHT" },
    { "SPECIAL", "B+C WHEN FULL", "B+C WHEN FULL" }
};
static void load_coach(void)
{
    unsigned n; const u8 *p = sec_find("SKCH", &n); if (!p || n < 4) return;
    int count = p[0] > 7 ? 7 : p[0];
    for (int k = 0; k < count; k++) { int o = 4 + k * 48; if ((unsigned)(o + 48) > n) break; memcpy(COACH[k].name, p + o, 15); COACH[k].name[15] = 0; memcpy(COACH[k].combo, p + o + 16, 15); COACH[k].combo[15] = 0; memcpy(COACH[k].hint, p + o + 32, 15); COACH[k].hint[15] = 0; }
}
static void load_cfg(void)
{
    unsigned n; const u8 *p = sec_find("SKCF", &n); if (!p || n < 80) return;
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

/* ---------------------------------------------------------------- software renderer */
#define RW 160
#define RH 96
#define CXS 80
#define CYS 48
#define FOC 112
#define NEARD 160
static u16 fb3[RW * RH], outb[320 * 240];
static short spl[RH], spr[RH];
static float camx, camy, camz, Rx, Ry, Rz, Ux, Uy, Uz, Fx, Fy, Fz;
static u16 uc(int r, int g, int b) { if (r > 255) r = 255; if (g > 255) g = 255; if (b > 255) b = 255; return (u16)(RGB15(r >> 3, g >> 3, b >> 3) | BIT(15)); }
static u16 shade(u16 c, int f) { int r = (c & 31) * f >> 5, g = ((c >> 5) & 31) * f >> 5, b = ((c >> 10) & 31) * f >> 5; return (u16)(RGB15(r, g, b) | BIT(15)); }
static void fill_poly(const int *v3, int n, u16 col)
{
    int ox[12], oy[12], od[12], m = 0, px[12], py[12], i;
    for (i = 0; i < n && i < 11; i++)
    {   const int *a = v3 + i * 3, *b = v3 + ((i + 1) % n) * 3; int ia = a[2] >= NEARD, ib = b[2] >= NEARD;
        if (ia) { ox[m] = a[0]; oy[m] = a[1]; od[m] = a[2]; m++; }
        if (ia != ib) { float t = (float)(NEARD - a[2]) / (float)(b[2] - a[2]); ox[m] = a[0] + (int)((b[0] - a[0]) * t); oy[m] = a[1] + (int)((b[1] - a[1]) * t); od[m] = NEARD; m++; }
    }
    if (m < 3) return;
    int miny = 9999, maxy = -9999;
    for (i = 0; i < m; i++)
    {   int x = CXS + (ox[i] * FOC) / od[i], y = CYS - (oy[i] * FOC) / od[i]; if (x < -3000) x = -3000; if (x > 3000) x = 3000; if (y < -3000) y = -3000; if (y > 3000) y = 3000;
        px[i] = x; py[i] = y; if (y < miny) miny = y; if (y > maxy) maxy = y; }
    if (maxy < 0 || miny >= RH) return;
    int y0c = miny < 0 ? 0 : miny, y1c = maxy >= RH ? RH - 1 : maxy;
    for (int y = y0c; y <= y1c; y++) { spl[y] = 32767; spr[y] = -32767; }
    for (i = 0; i < m; i++)
    {   int a = px[i], b = py[i], c = px[(i + 1) % m], d = py[(i + 1) % m]; if (b == d) { if (b >= 0 && b < RH) { int lo = a < c ? a : c, hi = a < c ? c : a; if (lo < spl[b]) spl[b] = lo; if (hi > spr[b]) spr[b] = hi; } continue; }
        if (b > d) { int t = a; a = c; c = t; t = b; b = d; d = t; }
        int slope = ((c - a) << 8) / (d - b), xx = (a << 8) + 128, ys = b < 0 ? 0 : b, ye = d >= RH ? RH - 1 : d; xx += slope * (ys - b);
        for (int y = ys; y <= ye; y++, xx += slope) { int x = xx >> 8; if (x < spl[y]) spl[y] = x; if (x > spr[y]) spr[y] = x; }
    }
    for (int y = y0c; y <= y1c; y++)
    {   int a = spl[y], b = spr[y]; if (a > b) continue; if (a < 0) a = 0; if (b > RW - 1) b = RW - 1; u16 *row = fb3 + y * RW; for (int x = a; x <= b; x++) row[x] = col; }
}
static void tc(const float *p, int *o)      /* world -> camera space, 1/128 m units */
{ float dx = p[0] - camx, dy = p[1] - camy, dz = p[2] - camz;
  o[0] = (int)((dx * Rx + dy * Ry + dz * Rz) * 128.0f); o[1] = (int)((dx * Ux + dy * Uy + dz * Uz) * 128.0f); o[2] = (int)((dx * Fx + dy * Fy + dz * Fz) * 128.0f); }
static void wpoly(const float *pts, int n, u16 col) { int v[12 * 3]; for (int i = 0; i < n && i < 12; i++) tc(pts + i * 3, v + i * 3); fill_poly(v, n, col); }
typedef struct { float x0, y0, z0, x1, y1, z1, h0, h1; u16 col; u8 kind; } Prim;
static Prim prim[320]; static int nprim;
static void pbox(float x0, float y0, float z0, float x1, float y1, float z1, u16 col)
{
    if (nprim >= 320) return; Prim *p = &prim[nprim++]; p->kind = 0;
    p->x0 = x0; p->y0 = y0; p->z0 = z0; p->x1 = x1; p->y1 = y1; p->z1 = z1; p->h0 = p->h1 = 0; p->col = col;
}
static void pwedge(float x0, float x1, float z0, float z1, float h0, float h1, u16 col)
{
    if (nprim >= 320) return; Prim *p = &prim[nprim++]; p->kind = 1;
    p->x0 = x0; p->x1 = x1; p->z0 = z0; p->z1 = z1; p->h0 = h0; p->h1 = h1; p->y0 = p->y1 = 0; p->col = col;
}
static void pslice(float x0, float x1, float z0, float z1, float h0, float h1, u16 col)
{
    if (nprim >= 320) return; Prim *p = &prim[nprim++]; p->kind = 2;
    p->x0 = x0; p->x1 = x1; p->z0 = z0; p->z1 = z1; p->h0 = h0; p->h1 = h1; p->y0 = p->y1 = 0; p->col = col;
}
static void pwall(float x, float zs, float dz, float qh, u16 col)
{
    if (nprim >= 320) return; Prim *p = &prim[nprim++]; p->kind = 3;
    p->x0 = p->x1 = x; p->z0 = zs; p->z1 = zs + dz; p->h0 = qh; p->h1 = 0; p->y0 = p->y1 = 0; p->col = col;
}
/* a real curved transition: 10 slices along the quarter circle, plywood panel bands, brighter toward the lip, end walls following the curve */
static void qpipe(float zs, float dz, float qh, const u8 *deck)
{
    const int N = 10; float xa = -AX, xb = AX;
    for (int k = 0; k < N; k++) {
        float t0 = k * 1.5708f / N, t1 = (k + 1) * 1.5708f / N, ya = qh * (1 - cosf(t0)), yb = qh * (1 - cosf(t1)), za = zs + dz * sinf(t0), zb = zs + dz * sinf(t1);
        int tone = 150 + k * 9 + ((k & 1) ? 12 : -6);
        u16 col = uc(tone * 1.0f * (deck[0] + 60) / 220, tone * 0.82f * (deck[1] + 60) / 220, tone * 0.56f * (deck[2] + 60) / 220);
        pslice(xa, xb, za, zb, ya, yb, col);
    }
    pwall(xa, zs, dz, qh, uc(104, 86, 58)); pwall(xb, zs, dz, qh, uc(92, 76, 52));
}
static void wbox8(const float *X, const float *Y, const float *Z, const u16 *cols, int mask)
{
    static const u8 QF[6][4] = { { 4, 6, 7, 5 }, { 2, 3, 7, 6 }, { 1, 0, 4, 5 }, { 3, 1, 5, 7 }, { 0, 2, 6, 4 }, { 0, 1, 3, 2 } };
    for (int f = 0; f < 6; f++) { if (!(mask & (1 << f))) continue; float q[12]; for (int k = 0; k < 4; k++) { int i = QF[f][k]; q[k * 3] = X[i]; q[k * 3 + 1] = Y[i]; q[k * 3 + 2] = Z[i]; } wpoly(q, 4, cols[f]); }
}
/* a box built from eight arbitrary corners: only the faces the camera can see are filled, so a body part may lean
 * (a shear along the box's own forward axis) or roll (a rotation about it) and still draw correctly. obox() cannot
 * do either, which is why the skater used to stay bolt upright with the board flat however the air went. */
static void wbx8(const float *X, const float *Y, const float *Z, const u16 *cols)
{
    static const u8 QF[6][4] = { { 4, 6, 7, 5 }, { 2, 3, 7, 6 }, { 1, 0, 4, 5 }, { 3, 1, 5, 7 }, { 0, 2, 6, 4 }, { 0, 1, 3, 2 } };
    float bcx = 0, bcy = 0, bcz = 0;
    for (int i = 0; i < 8; i++) { bcx += X[i]; bcy += Y[i]; bcz += Z[i]; }
    bcx *= 0.125f; bcy *= 0.125f; bcz *= 0.125f;
    for (int f = 0; f < 6; f++) {
        float fx = 0, fy = 0, fz = 0;
        for (int k = 0; k < 4; k++) { int i = QF[f][k]; fx += X[i]; fy += Y[i]; fz += Z[i]; }
        fx *= 0.25f; fy *= 0.25f; fz *= 0.25f;
        if ((fx - bcx) * (camx - fx) + (fy - bcy) * (camy - fy) + (fz - bcz) * (camz - fz) <= 0) continue;
        float q[12]; for (int k = 0; k < 4; k++) { int i = QF[f][k]; q[k * 3] = X[i]; q[k * 3 + 1] = Y[i]; q[k * 3 + 2] = Z[i]; }
        wpoly(q, 4, cols[f]);
    }
}
/* an oriented box that can lean and roll: centre x/z, bottom y, half width/depth, height, yaw, lean (metres of
 * forward shift per metre of height), roll (radians about the forward axis), lift (local height offset) */
static void obox_t(float cx, float y0, float cz, float hx, float h, float hz, float yaw, float lean, float bank, float roll, float lift, u16 col)
{
    float s = sinf(yaw), c = cosf(yaw), cr = cosf(roll), sr = sinf(roll), X[8], Y[8], Z[8];
    for (int i = 0; i < 8; i++) {
        float lx = (i & 1 ? hx : -hx), ly = (i & 4 ? h : 0) + lift, lz = (i & 2 ? hz : -hz);
        float rx = lx * cr - ly * sr, ry = lx * sr + ly * cr;      /* roll about the forward axis */
        float fw = lean * (ry - lift);                              /* the top of the box leans more than its foot */
        float sw = bank * (ry - lift);                              /* and it banks to one side in a spin */
        X[i] = cx + rx * c + lz * s + fw * s + sw * c;
        Z[i] = cz - rx * s + lz * c + fw * c - sw * s;
        Y[i] = y0 + ry;
    }
    u16 cols[6] = { shade(col, 34), shade(col, 17), shade(col, 25), shade(col, 20), shade(col, 30), shade(col, 12) };
    wbx8(X, Y, Z, cols);
}
static void draw_prim(const Prim *p)
{
    u16 top = shade(p->col, 34), side = shade(p->col, 25), dark = shade(p->col, 17);
    if (!p->kind) {
        float X[8], Y[8], Z[8];
        for (int i = 0; i < 8; i++) { X[i] = i & 1 ? p->x1 : p->x0; Z[i] = i & 2 ? p->z1 : p->z0; Y[i] = i & 4 ? p->y1 : p->y0; }
        int mask = 0; if (camy > p->y1) mask |= 1; if (camz > p->z1) mask |= 2; if (camz < p->z0) mask |= 4; if (camx > p->x1) mask |= 8; if (camx < p->x0) mask |= 16; if (camy < p->y0) mask |= 32;
        u16 cols[6] = { top, dark, side, dark, side, top };
        wbox8(X, Y, Z, cols, mask);
    } else if (p->kind == 2) {                 /* curved-slice top only: the quarter pipe is built from these, so the surface really curves */
        float A[3] = { p->x0, p->h0, p->z0 }, B[3] = { p->x1, p->h0, p->z0 }, C[3] = { p->x1, p->h1, p->z1 }, D[3] = { p->x0, p->h1, p->z1 }, q[12];
        memcpy(q, A, 12); memcpy(q + 3, B, 12); memcpy(q + 6, C, 12); memcpy(q + 9, D, 12); wpoly(q, 4, p->col);
    } else if (p->kind == 3) {                 /* the curved end wall: one polygon along the true quarter circle */
        float q[12 * 3]; int n = 0; float zs = p->z0, dz = p->z1 - p->z0, qh = p->h0;
        for (int k = 0; k <= 8; k++) { float t = k * 0.19635f; q[n * 3] = p->x0; q[n * 3 + 1] = qh * (1.0f - cosf(t)); q[n * 3 + 2] = zs + dz * sinf(t); n++; }
        q[n * 3] = p->x0; q[n * 3 + 1] = 0; q[n * 3 + 2] = zs + dz; n++; wpoly(q, n, p->col);
    } else {
        float A[3] = { p->x0, p->h0, p->z0 }, B[3] = { p->x1, p->h0, p->z0 }, C[3] = { p->x1, p->h1, p->z1 }, D[3] = { p->x0, p->h1, p->z1 };
        float A2[3] = { p->x0, 0, p->z0 }, B2[3] = { p->x1, 0, p->z0 }, C2[3] = { p->x1, 0, p->z1 }, D2[3] = { p->x0, 0, p->z1 };
        float q[12];
        #define FACE(a, b, c, d, col) do { memcpy(q, a, 12); memcpy(q + 3, b, 12); memcpy(q + 6, c, 12); memcpy(q + 9, d, 12); wpoly(q, 4, col); } while (0)
        FACE(A, B, C, D, top); FACE(A, D, D2, A2, side); FACE(B, C, C2, B2, dark); FACE(A, B, B2, A2, side); FACE(D, C, C2, D2, dark);
        #undef FACE
    }
}
/* an oriented box: centre x/z, bottom y, half width/depth, height, yaw in radians */
static void obox(float cx, float y0, float cz, float hx, float h, float hz, float yaw, u16 col)
{
    float s = sinf(yaw), c = cosf(yaw), X[8], Y[8], Z[8];
    for (int i = 0; i < 8; i++) { float lx = (i & 1 ? hx : -hx), lz = (i & 2 ? hz : -hz); X[i] = cx + lx * c + lz * s; Z[i] = cz - lx * s + lz * c; Y[i] = y0 + (i & 4 ? h : 0); }
    float ex = camx - cx, ez = camz - cz, exl = ex * c - ez * s, ezl = ex * s + ez * c; int mask = 0;
    if (camy > y0 + h) mask |= 1; if (ezl > hz) mask |= 2; if (ezl < -hz) mask |= 4; if (exl > hx) mask |= 8; if (exl < -hx) mask |= 16; if (camy < y0) mask |= 32;
    u16 cols[6] = { shade(col, 34), shade(col, 17), shade(col, 25), shade(col, 17), shade(col, 25), shade(col, 34) };
    wbox8(X, Y, Z, cols, mask);
}

/* the four show locations: 0 North Caldwell, 1 Satriale's, 2 Bada Bing, 3 Waste Management.
 * Same placement as the DS build, and the same data: each level's landmark (SKLM) says how far ahead of and
 * beside the spawn it stands, how wide and tall it is, its three colours and its decoration, so editing the
 * level in the park builder moves the same building in both engines. The anchor and the two facade axes come
 * from the level's spawn and yaw, so the two builds frame the neighbourhood the same way. */
static float lmx, lmz;               /* anchor: the middle of the facade's front line */
static float lux, luz;               /* u axis: along the facade */
static float lvx, lvz;               /* v axis: into the building */
static float lm_su = 1, lm_sh = 1;    /* the building is authored 9 m wide and 5.6 m tall, then scaled to fit */
static void lmb(float u0, float y0, float v0, float u1, float y1, float v1, int r, int g, int b)
{
    u0 *= lm_su; u1 *= lm_su; y0 *= lm_sh; y1 *= lm_sh;
    float xa = lmx + lux * u0 + lvx * v0, za = lmz + luz * u0 + lvz * v0;
    float xb = lmx + lux * u1 + lvx * v1, zb = lmz + luz * u1 + lvz * v1;
    pbox(xa < xb ? xa : xb, y0, za < zb ? za : zb, xa < xb ? xb : xa, y1, za < zb ? zb : za, uc(r, g, b));
}
/* The landmark is project data ('SKLM', the same section the DS engine reads, written by kit/nrkit.js from each
 * level's landmark): three colours, where it stands relative to the spawn, its frontage and height, and which
 * decoration to build. These rows are the fallback for a ROM with no SKLM section. */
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
    unsigned n; const u8 *p = sec_find("SKLM", &n);
    if (!p || n < 4) return;
    int c = p[0] > 4 ? 4 : p[0];
    for (int k = 0; k < c; k++) {
        int o = 4 + k * 40; if ((unsigned)(o + 40) > n) break;
        for (int j = 0; j < 3; j++) { LM_W[k][j] = p[o + 16 + j]; LM_R[k][j] = p[o + 19 + j]; LM_D[k][j] = p[o + 22 + j]; }
        LM_AHEAD[k] = (short)(p[o + 25] | (p[o + 26] << 8)) / 10.0f;
        LM_SIDE[k] = (short)(p[o + 27] | (p[o + 28] << 8)) / 10.0f;
        LM_WID[k] = p[o + 29] / 10.0f; LM_HGT[k] = p[o + 30] / 10.0f; LM_DEC[k] = p[o + 31] & 3;
    }
}
static void landmark_body(int which)
{
    const unsigned char *c = LM_W[which & 3], *r = LM_R[which & 3], *d = LM_D[which & 3];
    int decor = LM_DEC[which & 3];
    lm_su = LM_WID[which & 3] / 9.0f; lm_sh = LM_HGT[which & 3] / 5.6f;
    lmb(-4.5f, 0, 0, 4.5f, 5.6f, 2.2f, c[0], c[1], c[2]);                      /* the place itself */
    lmb(-4.9f, 5.6f, -0.3f, 4.9f, 6.6f, 2.5f, r[0], r[1], r[2]);               /* roof / fascia */
    lmb(-2.2f, 0, -0.2f, -0.6f, 2.9f, -0.02f, 24, 22, 20);                             /* doorway, dark */
    lmb(-2.0f, 0, -0.24f, -0.8f, 2.6f, -0.12f, d[0], d[1], d[2]);                       /* door panel, lit */
    lmb(-4.2f, 1.3f, -0.2f, -2.5f, 3.4f, -0.02f, 30, 32, 36);                          /* left window frame */
    lmb(-3.9f, 1.5f, -0.24f, -2.8f, 3.2f, -0.12f, 200, 238, 250);                      /* left window, lit */
    lmb(0.2f, 1.4f, -0.2f, 2.2f, 3.3f, -0.02f, 30, 32, 36);                            /* right window frame */
    lmb(0.5f, 1.6f, -0.24f, 1.9f, 3.1f, -0.12f, 200, 238, 250);                        /* right window, lit */
    if (decor == 1) {
        for (int i = 0; i < 6; i++)                                                    /* pork-store striped awning band */
            lmb(-4.2f + i * 1.4f, 2.9f, -0.42f, -2.8f + i * 1.4f, 3.8f, -0.02f,
                (i & 1) ? 236 : 190, (i & 1) ? 236 : 44, (i & 1) ? 232 : 44);
        lmb(-2.9f, 3.9f, -0.3f, 2.9f, 4.9f, -0.02f, 240, 236, 228);                    /* sign board */
        lmb(-2.1f, 4.05f, -0.36f, 2.1f, 4.7f, -0.08f, 226, 132, 150);                  /* sign lettering */
        lmb(-4.6f, 0, -1.0f, -3.9f, 1.1f, 3.0f, 154, 122, 82);                         /* pork-store crates */
    } else if (decor == 2) {
        lmb(-4.3f, 3.6f, -0.32f, 4.3f, 4.6f, -0.02f, r[0], r[1], r[2]);                /* neon band in the roof colour */
        lmb(-1.2f, 0, -0.24f, 1.2f, 2.7f, -0.02f, d[0], d[1], d[2]);                   /* lit doorway */
        for (int i = 0; i < 3; i++) lmb(-4.0f + i * 2.8f, 0.8f, -0.12f, -3.5f + i * 2.8f, 3.4f, 0.02f, 236, 90, 220);
    } else if (decor == 3) {
        lmb(-4.4f, 3.9f, -0.3f, 4.4f, 5.0f, -0.02f, r[0], r[1], r[2]);                /* depot fascia */
        for (int i = 0; i < 3; i++) lmb(-4.0f + i * 2.8f, 0, -0.9f, -2.8f + i * 2.8f, 1.4f, 1.6f, 44, 124, 66);   /* dumpsters */
        lmb(2.2f, 0, -0.26f, 4.2f, 2.8f, -0.02f, d[0], d[1], d[2]);                    /* roller door */
    } else {
        lmb(-4.4f, 0, -1.0f, -3.4f, 1.2f, 3.0f, 46, 132, 64);                          /* hedge by the house */
        lmb(-4.2f, 5.6f, -0.2f, -0.4f, 7.0f, 1.6f, r[0], r[1], r[2]);                  /* gable in the roof colour */
    }
}
static void landmarks(int which)
{
    const float AHEAD = LM_AHEAD[which & 3], SIDE = LM_SIDE[which & 3];   /* from the project's level data */
    float yw = PK->yaw / DEG, fx = sinf(yw), fz = cosf(yw);
    float lx = cosf(yw), lz = -sinf(yw);                      /* the skater's left: the facade runs this way */
    lmx = PK->sx + fx * AHEAD + lx * SIDE;
    lmz = PK->sz + fz * AHEAD + lz * SIDE;
    if (fabsf(fz) >= fabsf(fx)) { lux = lx >= 0 ? 1 : -1; luz = 0; lvx = 0; lvz = fz >= 0 ? 1 : -1; }
    else { lux = 0; luz = lz >= 0 ? 1 : -1; lvx = fx >= 0 ? 1 : -1; lvz = 0; }
    landmark_body(which);
}

/* ---------------------------------------------------------------- park geometry */
static void build_park(void)
{
    nprim = 0; const Park *K = PK;
    float kf = AX / 18.2f, qz0 = AZ - 4.2f, qz1 = AZ - 2.2f;          /* kf: how much bigger than the old 36 m slab this level is */
    for (int i = 0; i < 18; i++) {                                   // skyline beyond the walls
        float x0 = (-54 + i * 6.0f) * kf, h = 7 + ((i * 37) % 11) * 1.4f; int g = 44 + (i * 23) % 24;
        pbox(x0, 0, -AZ - 42, x0 + 5.2f * kf, h, -AZ - 38, uc(g, g + 6, g + 22));
        pbox(x0, 0, AZ + 38, x0 + 5.2f * kf, h * 0.8f, AZ + 42, uc(g - 8, g, g + 18));
    }
    pbox(-AX - 44, -0.08f, -AZ - 44, AX + 44, -0.03f, -AZ, uc(58, 92, 54));      // grass beyond the walls
    pbox(-AX - 44, -0.08f, AZ, AX + 44, -0.03f, AZ + 44, uc(58, 92, 54));
    pbox(-AX, -0.05f, -AZ, AX, 0, AZ, uc(K->slab[0], K->slab[1], K->slab[2]));
    pbox(-AX - 0.4f, 0, -AZ, -AX, 3.0f, AZ, uc(K->walls[0], K->walls[1], K->walls[2]));
    pbox(AX, 0, -AZ, AX + 0.4f, 3.0f, AZ, uc(K->walls[0], K->walls[1], K->walls[2]));
    pbox(-AX - 0.4f, 0, -AZ - 0.4f, AX + 0.4f, 3.4f, -AZ, uc(K->walls[0], K->walls[1], K->walls[2]));
    for (int i = 0; i < 6; i++) {                                     // painted murals
        float z0 = (-13 + i * 4.3f) * (AZ / 16.2f), zl = 3.2f * (AZ / 16.2f);
        pbox(-AX + 0.01f, 0.4f, z0, -AX + 0.04f, 2.5f, z0 + zl, uc(70 + i * 26, 40 + (i % 3) * 60, 200 - i * 22));
        pbox(AX - 0.04f, 0.6f, z0 + 0.6f, AX - 0.01f, 2.2f, z0 + zl - 0.2f, uc(220 - i * 22, 90 + (i % 2) * 80, 60 + i * 24));
    }
    pbox(-AX - 0.4f, 3.4f, -AZ - 0.5f, AX + 0.4f, 6.2f, -AZ - 0.1f, uc(70, 108, 188));   // billboard over the back wall
    pbox(-6.0f, 3.9f, -AZ - 0.1f, 6.0f, 5.7f, -AZ - 0.05f, uc(230, 60, 120));
    if (K->qh > 0) {                                                  // curved quarter pipes (drawn as steep wedges) + deck
        qpipe(qz0 - 0.4f, 2.4f, K->qh, K->deck);
        qpipe(-qz0 + 0.4f, -2.4f, K->qh, K->deck);
        pbox(-AX, K->qh - 0.12f, qz1, AX, K->qh, AZ, uc(K->deck[0] + 30, K->deck[1] + 20, K->deck[2] + 10));
        pbox(-AX, K->qh - 0.12f, -AZ, AX, K->qh, -qz1, uc(K->deck[0] + 30, K->deck[1] + 20, K->deck[2] + 10));
        pbox(-AX, K->qh, qz1 - 0.12f, AX, K->qh + 0.1f, qz1 + 0.02f, uc(206, 212, 226));
        pbox(-AX, K->qh, -qz1 - 0.02f, AX, K->qh + 0.1f, -qz1 + 0.12f, uc(206, 212, 226));
    }
    for (int i = 0; i < K->nramp; i++) {                               // kickers, spines and funboxes
        const Ramp *r = &K->ramp[i]; float x0 = r->x - r->hw, x1 = r->x + r->hw;
        if (r->kind == 0) { pwedge(x0, x1, r->z - r->hd, r->z, 0, r->h, uc(198, 168, 112)); pwedge(x0, x1, r->z, r->z + r->hd, r->h, 0, uc(198, 168, 112)); }
        else { float td = r->hd * 0.4f; pwedge(x0, x1, r->z - r->hd, r->z - td, 0, r->h, uc(198, 168, 112)); pbox(x0, 0, r->z - td, x1, r->h, r->z + td, uc(210, 182, 126)); pwedge(x0, x1, r->z + td, r->z + r->hd, r->h, 0, uc(198, 168, 112)); }
    }
    for (int i = 0; i < K->nrail; i++) {                               // rails: galvanised bar on dark posts
        const Rail *r = &K->rail[i]; float t = 0.055f;
        if (r->z0 == r->z1) {
            pbox(r->x0, r->h - t, r->z0 - t, r->x1, r->h + t, r->z0 + t, uc(206, 212, 228));
            pbox(r->x0, r->h + t, r->z0 - 0.02f, r->x1, r->h + t + 0.03f, r->z0 + 0.02f, uc(246, 248, 255));
            for (float x = r->x0; x <= r->x1 + 0.01f; x += (r->x1 - r->x0) / 3) pbox(x - 0.045f, 0, r->z0 - 0.045f, x + 0.045f, r->h, r->z0 + 0.045f, uc(66, 70, 82));
        } else {
            pbox(r->x0 - t, r->h - t, r->z0, r->x0 + t, r->h + t, r->z1, uc(206, 212, 228));
            pbox(r->x0 - 0.02f, r->h + t, r->z0, r->x0 + 0.02f, r->h + t + 0.03f, r->z1, uc(246, 248, 255));
            for (float z = r->z0; z <= r->z1 + 0.01f; z += (r->z1 - r->z0) / 3) pbox(r->x0 - 0.045f, 0, z - 0.045f, r->x0 + 0.045f, r->h, z + 0.045f, uc(66, 70, 82));
        }
    }
    for (int i = 0; i < K->nobs; i++) {                                // dumpster or stair block
        const Obst *o = &K->obs[i];
        if (K->qh > 0) {
            pbox(o->x0, 0.1f, o->z0, o->x1, o->h, o->z1, uc(38, 96, 58));
            pbox(o->x0 - 0.05f, o->h - 0.18f, o->z0 - 0.05f, o->x1 + 0.05f, o->h - 0.12f, o->z1 + 0.05f, uc(26, 70, 44));
            pbox(o->x0 + 0.15f, 0.55f, o->z1, o->x1 - 0.15f, 0.68f, o->z1 + 0.02f, uc(240, 200, 40));
        } else {
            for (int s = 0; s < 4; s++) { float hh = o->h * (s + 1) / 4; pbox(o->x0, 0, o->z0 + (o->z1 - o->z0) * s / 4, o->x1, hh, o->z0 + (o->z1 - o->z0) * (s + 1) / 4, uc(150 - s * 6, 150 - s * 6, 158 - s * 6)); }
            pbox(o->x0 - 0.05f, o->h, o->z1 - 0.05f, o->x1 + 0.05f, o->h + 0.06f, o->z1 + 0.05f, uc(220, 180, 40));
        }
    }
    for (int i = 0; i < 4; i++) {                                      // lamp posts
        float x = (-15 + i * 9.0f) * kf, lz = -AZ * 0.63f;
        pbox(x, 0, lz, x + 0.16f, 4, lz + 0.16f, uc(58, 60, 70));
        pbox(x - 0.5f, 4, lz - 0.2f, x + 0.6f, 4.12f, lz + 0.3f, uc(58, 60, 70));
        pbox(x - 0.4f, 3.92f, lz - 0.12f, x + 0.5f, 4.0f, lz + 0.22f, uc(255, 244, 190));
    }
    for (int i = 0; i < 3; i++) {                                      // planters with trees
        float x = (-12 + i * 12.0f) * kf, z = AZ * 0.59f;
        pbox(x - 0.8f, 0, z - 0.8f, x + 0.8f, 0.5f, z + 0.8f, uc(130, 130, 140));
        pbox(x - 0.7f, 0.5f, z - 0.7f, x + 0.7f, 0.54f, z + 0.7f, uc(90, 70, 40));
        pbox(x - 0.1f, 0.5f, z - 0.1f, x + 0.1f, 2.2f, z + 0.1f, uc(100, 70, 40));
        pbox(x - 0.9f, 2.0f, z - 0.9f, x + 0.9f, 3.0f, z + 0.9f, uc(50, 140, 60));
        pbox(x - 0.6f, 2.9f, z - 0.6f, x + 0.6f, 3.5f, z + 0.6f, uc(70, 170, 80));
    }
    for (int i = 0; i < 2; i++) {                                      // benches
        float x = (-6 + i * 12.0f) * kf, bz = AZ * 0.47f;
        pbox(x - 1, 0.42f, bz, x + 1, 0.5f, bz + 0.5f, uc(150, 100, 60));
        pbox(x - 0.9f, 0, bz + 0.1f, x - 0.8f, 0.42f, bz + 0.4f, uc(60, 60, 66));
        pbox(x + 0.8f, 0, bz + 0.1f, x + 0.9f, 0.42f, bz + 0.4f, uc(60, 60, 66));
    }
    load_landmarks();
    landmarks(CAMP_N ? (CAMP_I & 3) : 0);
}

/* ---------------------------------------------------------------- world state */
static float lastrise;
static float sx, sz, sy, vy, yaw, yawvis, spd, camyaw, spin, gbal, gvel, gpos, mbal, mvel, bs, airbank;
static int quit_title;
static int air, grind = -1, gtype, gdir, bail_t, manual, special, score, combo_pts, combo_n, timer, letters, did_gap, msg_t, best_combo, best_grind, best_manual, gframes, mframes, crouch, grab, over_obs, air_t, finished;
static int vert, vturn_done; static float vz_air;
static int land_win, bank_t, rev_t, stall_t, hp_done, wr_t, wr_side, sp_drain; static float wr_yaw;   /* THPS rules: combo grace window, revert window, lip stall, wall ride */
static int flip_t, flip_n;   /* air flips: the window for a second and third flip in the same air */
static int man_tap, man_tap_t, man_pad;   /* D-pad manual chain (tap UP then DOWN), and man_pad: it needs no C-down held */
static int crouch_t, sw, air_lv, lv_t, q180_t, q180_dir, qtap_dir, qtap_t, xfer_spine, xfer_hip, xfer_done, bail_tot = 60, bail_getup = 15;   /* WP-7.160 movement state */
static float air_att, cam_spd, air_spin_acc;
static unsigned rep_h[24]; static int rep_n[24], rep_c;   /* tricks already done in this combo: repeats score less */      /* vert: a real quarter-pipe air - out over the lip, hang, turn at the apex, drop back in */
static char combo_str[64], msg[40];
static const char *LWORD = "SKATERS";

static float surf(float x, float z, float *gx, float *gz)          // ground height under (x, z) and its slope
{
    float az = fabsf(z), sgn = z < 0 ? -1.0f : 1.0f, qh = PK->qh; *gx = 0; *gz = 0;
    if (qh > 0) {
        if (az >= AZ - 4.2f && az < AZ - 2.2f) { float u = (az - (AZ - 4.2f)) * 0.5f; if (u > 0.985f) u = 0.985f; float r = sqrtf(1 - u * u); *gz = sgn * (qh * 0.5f) * u / r; return qh * (1 - r); }
        if (az >= AZ - 2.2f) return qh;
    }
    float best = 0;
    for (int i = 0; i < PK->nramp; i++) {
        const Ramp *r = &PK->ramp[i]; float dx = x - r->x, dz = z - r->z, adz = fabsf(dz);
        if (fabsf(dx) >= r->hw || adz >= r->hd) continue;
        float h, g;
        if (r->kind == 0) { h = r->h * (1 - adz / r->hd); g = r->h / r->hd; }
        else { float td = r->hd * 0.4f; if (adz < td) { h = r->h; g = 0; } else { h = r->h * (r->hd - adz) / (r->hd - td); g = r->h / (r->hd - td); } }
        if (h >= best) { best = h; *gz = (dz < 0 ? 1.0f : -1.0f) * g; }
    }
    return best;
}
static int rnd(void) { static unsigned s = 0x2545f491u; s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s & 0x7fffffff; }
static void say(const char *s) { strncpy(msg, s, 39); msg[39] = 0; msg_t = 120; }
static void add_trick(const char *name, int pts)
{
    h_blip(520 + combo_n * 70, 0);
    {   /* THPS: the same trick again in one combo is worth 100%, 75%, 50%, then 25% */
        unsigned h = 5381; for (const char *p = name; *p; p++) h = h * 33 + (unsigned char)*p;
        int k = 0; while (k < rep_c && rep_h[k] != h) k++;
        if (k == rep_c && rep_c < 24) { rep_h[rep_c] = h; rep_n[rep_c++] = 0; }
        int r = k < 24 ? rep_n[k]++ : 3; if (r > 3) r = 3; pts = pts * (4 - r) / 4;
    }
    if (sw) pts += pts / 10;   /* switch stance: a small bonus (10%) */
    special += pts / 22 + 1; if (special > 100) special = 100;   /* the meter fills as tricks are done, not when they are banked */
    combo_pts += pts; combo_n++;
    if (strlen(combo_str) + strlen(name) + 4 < sizeof combo_str) { if (combo_str[0]) strcat(combo_str, " + "); strcat(combo_str, name); }
    else strcpy(combo_str, name);
}
static void bank(void)
{
    if (!combo_n) return;
    int total = combo_pts * combo_n;
    score += total;
    if (combo_n > best_combo) best_combo = combo_n;
    char b[48]; sprintf(b, "%d x %d = %d", combo_pts, combo_n, total); say(b);
    h_blip(880, 1); h_blip(1320, 0);
    combo_pts = combo_n = 0; combo_str[0] = 0; rep_c = 0; bank_t = 0; land_win = 0;
}
static void bail(void)
{
    h_shot(1); h_blip(110, 0);
    { int ah = air_t; bail_getup = 15 + (ah > 40 ? 20 : ah / 2); if (bail_getup > 35) bail_getup = 35; bail_tot = 22 + 20 + bail_getup; }
    bail_t = bail_tot; flip_t = flip_n = 0; airbank = 0; combo_pts = combo_n = 0; combo_str[0] = 0; grind = -1; manual = 0; grab = 0; air = 0; vert = 0; vy = 0; special = 0; gframes = mframes = 0; rep_c = 0; bank_t = rev_t = wr_t = 0; say("BAIL!");   /* THPS: a bail loses the combo and empties the special meter */
    sw = 0; air_att = 0; air_lv = lv_t = q180_t = qtap_dir = qtap_t = xfer_spine = xfer_hip = xfer_done = crouch_t = 0;
}
static void land(void)
{
    int fromvert = vert, ah = air_t; vert = 0;
    air = 0; vy = 0; flip_t = flip_n = 0; h_shot(0); airbank = 0;
    float sp = fmodf(fabsf(spin), 180.0f); if (sp > 90) sp = 180 - sp;
    float tol = CF.land_base * CF.land_win; if (sw) tol -= 8.0f; if (tol < 20.0f) tol = 20.0f;
    if (sp > tol || fabsf(bs) > 80.0f * CF.land_win) { bail(); air_t = 0; return; }   /* forgiving, as in the DS skater: only a clearly sideways landing bails */   /* landed sideways, or before the board came round */
    air_t = 0; wr_t = 0; grab = 0;
    if (xfer_spine && xfer_done) add_trick("SPINE TRANSFER", 200);
    else if (xfer_hip && xfer_done) add_trick("HIP TRANSFER", 350);
    xfer_spine = xfer_hip = xfer_done = 0;
    int half = (int)((fabsf(spin) + 55) / 180);
    if (half) { char b[16]; sprintf(b, "%d SPIN", half * 180); add_trick(b, half * 150); }
    if (half & 1) sw = !sw;   /* an odd number of half turns lands in switch stance */
    if (fromvert && ah > 22) add_trick(ah > 44 ? "BIG AIR" : "VERT AIR", ah * 4);
    yaw += spin; spin = 0; yawvis = yaw;   /* the spin never changed where the skater was travelling (heading = yaw + spin), so a fakie landing rolls on the same way */
    air_att = 0; air_lv = lv_t = q180_t = qtap_dir = qtap_t = 0;
    bank_t = 14; land_win = 1; rev_t = fromvert ? 22 : 0;   /* a short window to manual or revert and keep the combo; otherwise it banks */
}
static const char *GRIND_N[9] = { "50-50", "NOSEGRIND", "5-0 GRIND", "BOARDSLIDE", "NOSESLIDE", "AXLE STALL", "ROCK TO FAKIE", "DISASTER", "DARKSLIDE" };
static const int GRIND_P[9] = { 100, 140, 140, 180, 200, 220, 280, 320, 900 };
static const char *GRAB_N[6] = { "INDY", "NOSEGRAB", "TAILGRAB", "MELON", "STALEFISH", "METHOD" };
static const int GRAB_P[6] = { 80, 90, 90, 100, 110, 150 };
static int try_grind(unsigned kh, int dirx, int held)                    // snap to the nearest rail / ledge / coping line
{
    if (held && air && vy > -0.02f) return 0;
    float rad = held ? 3.4f : 0.9f;   /* tight on a fresh press, wide only for held X */
    int lip = vert;                                       /* in vert the coping is a lip: stall on it instead of grinding */
    for (int i = 0; i < nrl; i++) {
        const Rail *r = &rl[i];
        float rx = r->x1 - r->x0, rz = r->z1 - r->z0, len = sqrtf(rx * rx + rz * rz);
        if (len < 0.1f) continue;
        float t = ((sx - r->x0) * rx + (sz - r->z0) * rz) / (len * len);
        if (t < 0 || t > 1) continue;
        float px = r->x0 + rx * t - sx, pz = r->z0 + rz * t - sz;
        if (px * px + pz * pz < rad && sy > r->h - (held ? 1.2f : 0.9f) && sy < r->h + (held ? 1.9f : 1.6f)) {
            grind = i; gpos = t * len; gbal = 0; gvel = 0; grab = 0; air = 0; vert = 0; manual = 0; gframes = 0;
            gdir = (sinf(yaw / DEG) * rx + cosf(yaw / DEG) * rz) >= 0 ? 1 : -1;
            yaw = atan2f(rx * gdir, rz * gdir) * DEG; yawvis = yaw;
            gtype = (kh & KEY_UP) ? 1 : (kh & KEY_DOWN) ? 2 : dirx ? 3 : 0;
            if ((kh & KEY_UP) && dirx) gtype = 4;
            if (r->kind == 2 && gtype > 2) gtype = 0;
            if (r->kind == 2 && lip) { gtype = (kh & KEY_UP) ? 6 : (kh & KEY_DOWN) ? 7 : 5; stall_t = 0; hp_done = 0; }
            else if ((kh & KEY_Y) && special >= 100) { gtype = 8; special = 0; }   /* special grind: grab button held as you lock on, meter full */
            bank_t = 0; wr_t = 0;
            add_trick(GRIND_N[gtype], GRIND_P[gtype]);
            return 1;
        }
    }
    return 0;
}
static int goal_ok(int i)
{
    const Goal *g = &PK->goal[i]; int target = g->type == 0 && CF.goal ? CF.goal : g->val;
    switch (g->type) { case 0: return score >= target; case 1: return letters == 127; case 2: return did_gap; case 3: return best_combo >= g->val; case 4: return best_grind >= g->val; case 5: return best_manual >= g->val; default: return (int)(fabsf(spin)) >= g->val; }
}
static void reset_run(void)
{
    if (CAMP_N) select_level(CAMP_I); else load_custom_park(CF.park);
    PK = (CAMP_N || have_custom) ? &CUSTOM : &PARKS[CF.park];
    nrl = 0; for (int i = 0; i < PK->nrail && nrl < 8; i++) rl[nrl++] = PK->rail[i];
    if (PK->qh > 0) { rl[nrl++] = (Rail){ -AX + 0.2f, -(AZ - 2.2f), AX - 0.2f, -(AZ - 2.2f), PK->qh + 0.05f, 2 }; rl[nrl++] = (Rail){ -AX + 0.2f, AZ - 2.2f, AX - 0.2f, AZ - 2.2f, PK->qh + 0.05f, 2 }; }
    AX = PK->ax > 0 ? PK->ax : 18.2f; AZ = PK->az > 0 ? PK->az : 16.2f;
    lastrise = 0; sx = PK->sx; sz = PK->sz; sy = 0; vy = 0; yaw = PK->yaw; yawvis = yaw; camyaw = yaw; cam_spd = 0; spd = 0; air = 0; vert = 0; grind = -1; grab = 0; bail_t = 0; manual = 0;
    score = combo_pts = combo_n = special = letters = did_gap = 0; combo_str[0] = 0; msg_t = 0; timer = CF.seconds * 60;
    best_combo = best_grind = best_manual = gframes = mframes = 0; spin = gbal = gvel = gpos = mbal = mvel = bs = airbank = 0; finished = 0; crouch = 0; flip_t = flip_n = 0; man_pad = man_tap_t = 0;
    crouch_t = 0; sw = 0; air_att = 0; air_lv = lv_t = q180_t = qtap_dir = qtap_t = xfer_spine = xfer_hip = xfer_done = 0; bail_tot = 60; bail_getup = 15; air_t = 0;
    build_park(); say("GO SKATE!");
}

/* ---------------------------------------------------------------- game step */
static void step(unsigned kh, unsigned kd, unsigned ku)
{
    if (msg_t) msg_t--;
    if (finished) {
        if (kd & KEY_A) { if (CAMP_N && (CAR.goals[CAMP_I] & 7) && CAMP_I + 1 < CAMP_N) CAMP_I++; reset_run(); }
        if (kd & KEY_B) quit_title = 1;
        return; }
    if (timer > 0) timer--;
    /* THPS: when the clock hits zero the run ends once the combo in progress lands (or bails), not in mid-air */
    if (timer == 0 && !(air || grind >= 0 || manual || bail_t || (combo_n && bank_t))) { bank(); finished = 1; say("TIME UP"); if (CAMP_N) { int g = 0; for (int k = 0; k < 3; k++) if (goal_ok(k)) g |= 1 << k; if (g) { CAR.goals[CAMP_I] |= (unsigned char)g; } if ((unsigned)score > CAR.hi[CAMP_I]) CAR.hi[CAMP_I] = (unsigned)score; if (car_all_clear()) CAR.ending = 1; car_save(); } return; }
    if (timer == 1) say("TIME UP - FINISH THE COMBO");
    if (rev_t) rev_t--;
    if (bank_t && !air && grind < 0 && !manual && !bail_t && --bank_t == 0) bank();
    if (combo_n == 0 && special > 0 && special < 100 && ++sp_drain >= 20) { sp_drain = 0; special--; }   /* an idle meter drains slowly */
    int dirx = (kh & KEY_RIGHT) ? 1 : (kh & KEY_LEFT) ? -1 : 0;
    int diry = (kh & KEY_UP) ? 1 : (kh & KEY_DOWN) ? -1 : 0;
    if (bail_t) { if (--bail_t == 0) { spd = 0; vy = 0; air = 0; } return; }

    if (grind >= 0) {
        const Rail *r = &rl[grind];
        float len = sqrtf((r->x1 - r->x0) * (r->x1 - r->x0) + (r->z1 - r->z0) * (r->z1 - r->z0));
        if (len < 0.1f) len = 0.1f;
        if (gtype < 5) { gpos += gdir * (spd < 0.1f ? 0.1f : spd); spd *= 0.9992f; if (spd < 0.08f) spd = 0.08f; } else { stall_t++; spd = 0; }   /* rails bleed a little speed */
        gvel = gvel * 0.9f + (rnd() % 200 - 100) * 0.00001f * CF.balance + gbal * 0.0008f + dirx * 0.0035f * (gdir < 0 ? -1 : 1);   /* damped, so a grind can be held and steered */
        gbal += gvel;
        combo_pts += gtype >= 5 ? 7 : gtype == 8 ? 12 : 4; if (++gframes > best_grind) best_grind = gframes;
        float t = gpos / len;
        sx = r->x0 + (r->x1 - r->x0) * t; sz = r->z0 + (r->z1 - r->z0) * t; sy = r->h;
        if (fabsf(gbal) > 1.3f) { gframes = 0; bail(); return; }
        if (gtype >= 5 && gtype <= 7) {                 /* lip trick: hold the balance; A, or the time running out, drops back in */
            sx = r->x0 + (r->x1 - r->x0) * (gpos / len);
            if ((kd & KEY_B) && !hp_done) { hp_done = 1; add_trick("HANDPLANT", 300); }
            if ((kd & KEY_A) || (kd & KEY_X) || stall_t >= 40) {
                grind = -1; air = 1; vert = 1; vturn_done = 1; air_t = 0; vy = 0.03f; spin = 0; spd = 0.09f; gframes = 0;
                yaw = sz > 0 ? 180.0f : 0.0f; yawvis = yaw; sz = sz > 0 ? AZ - 2.3f : -(AZ - 2.3f); vz_air = sz > 0 ? -0.02f : 0.02f; add_trick("DROP IN", 120);
            }
        }
        else if (t < 0 || t > 1 || (kd & KEY_A)) {      /* off the end or ollied out: the combo carries on into the air */
            grind = -1; air = 1; air_t = 0; gframes = 0; vy = (kd & KEY_A) ? 0.16f : 0.08f; spin = 0; bs = 0;
            if (kd & KEY_A) add_trick("GRIND OLLIE OUT", 40);
        }
    } else if (!air) {
        float gx, gz; float gy = surf(sx, sz, &gx, &gz);
        sy = gy;
        if (!manual) yaw -= dirx * CF.turn_rate;
        yawvis += (yaw - yawvis) * 0.5f;
        int onramp = PK->qh > 0 && fabsf(sz) >= AZ - 4.2f;
        int mhold = (kh & KEY_L) != 0;   /* C-down: the old manual key, kept */
        {   /* manual: C-down + up/down, or tap the D-pad UP then DOWN (nose: DOWN then UP), as the owner asked.
             * The 30-frame window and a held second direction let a slow pad make the move. */
            int tap = (kd & KEY_DUP) ? 1 : (kd & KEY_DDOWN) ? -1 : 0;
            if (man_tap_t) man_tap_t--;
            if (tap) { if (man_tap_t && man_tap == -tap && !manual && spd > 0.02f && !onramp) { manual = -tap; man_pad = 1; mbal = 0; mvel = 0; mframes = 0; bank_t = 0; land_win = 0; add_trick(manual > 0 ? "MANUAL" : "NOSE MANUAL", 60); } man_tap = tap; man_tap_t = 30; }
        }
        if (mhold || man_pad) {                                 // manual: balance with left/right
            if (!manual && diry && spd > 0.02f && !onramp) { manual = diry; man_pad = 0; mbal = 0; mvel = 0; mframes = 0; bank_t = 0; land_win = 0;
                if ((kh & KEY_Y) && special >= 100) { special = 0; add_trick("CASPER", 700); } else add_trick(diry > 0 ? "MANUAL" : "NOSE MANUAL", 60); }
            if (manual) {
                spd -= 0.0008f; if (spd < 0.02f) spd = 0.02f;   /* manuals bleed a little speed */
                mvel = mvel * 0.92f + (rnd() % 200 - 100) * 0.00001f * CF.balance + mbal * 0.0009f - diry * 0.001f * manual + dirx * 0.0015f;
                mbal += mvel; combo_pts += 2; if (++mframes > best_manual) best_manual = mframes;
                if (fabsf(mbal) > 1.3f) { mframes = 0; bail(); return; }
            }
        } else if (manual) { manual = 0; bank_t = 14; }   /* off the manual: a moment to ollie or manual again before it banks */
        if (manual && (ku & KEY_A)) { manual = 0; man_pad = 0; bank_t = 45; }   /* ollie out of a pad manual: the N64 ollie lives in the !manual block, so the manual must end first */
        if (!manual) man_pad = 0;
        if (!manual) {
            float cap = CF.cap * (special >= 100 ? 1.12f : 1.0f);   /* a full special meter: THPS's boosted stats */
            float cbonus = 0;
            if (kh & KEY_DOWN) spd -= 0.006f; else if (spd < cap && !onramp) spd += 0.0045f * CF.push_pow;
            if ((kh & KEY_UP) && !onramp && spd < cap) spd += 0.006f * CF.push_pow;   /* UP pushes */
            if (spd < 0) spd = 0;
            { int hb = (kh & KEY_A) != 0; if (hb) { if (crouch_t < 30) crouch_t++; } else if (!(ku & KEY_A)) crouch_t = 0; crouch = hb; }
            cbonus = 0.020f * (crouch_t > 30 ? 30 : crouch_t) / 30.0f;   /* longer crouch: higher ollie */
            if (onramp) {                                       /* gravity on the transition: climbing sheds speed, rolling down gains it, crouching pumps it */
                float up = cosf(yaw / DEG) * (sz < 0 ? -1.0f : 1.0f), sl = fabsf(gz); if (sl > 1.2f) sl = 1.2f;
                float fu = fabsf(up) + 0.3f; if (fu > 1) fu = 1;
                spd += (up > 0 ? -1.0f : 1.0f) * (0.0012f + 0.0034f * sl) * fu;
                if (crouch && up < 0) spd += CF.pump;
                if (spd > 0.22f) spd = 0.22f;
            }
            if (onramp && spd < 0.012f) { yaw = sz > 0 ? 180 : 0; yawvis = yaw; spd = 0.05f; }
            if ((kd & KEY_R) && rev_t > 0) { rev_t = 0; bank_t = 18; land_win = 0; add_trick("REVERT", 150); yaw += 180; yawvis = yaw - 180; spd = spd < 0.08f ? 0.08f : spd * 0.96f; h_shot(0); }   /* after a vert landing: revert slows a little */
            if (ku & KEY_A) { if (bank_t && combo_n && land_win) bank();   /* landed plain: an ollie starts a new combo (out of a manual or revert it carries on) */
                h_shot(0); air = 1; air_t = 0; vy = CF.pop + spd * 0.09f + cbonus; spin = 0; bs = 0; crouch = 0; crouch_t = 0; if (kh & KEY_UP) { vy *= 0.93f; add_trick("NOLLIE", 30); sw = 1; } else add_trick("OLLIE", 10);
                if (fabsf(sx) > AX - 2.0f && sx * sinf(yaw / DEG) > 0 && spd > 0.06f) { yaw = -yaw; yawvis = yaw; add_trick("WALLIE", 120); } }
            if ((kd & KEY_B) && spd > 0.04f) {                  // flat-ground flip: pop and flip together
                if (bank_t && combo_n && land_win) bank();
                air = 1; air_t = 0; vy = 0.171f + spd * 0.09f + cbonus; spin = 0; crouch = 0; crouch_t = 0;
                if (diry > 0 && dirx) { bs = -360; add_trick("VARIAL HEELFLIP", 160); }
                else if (diry < 0 && dirx) { bs = 360; add_trick("HARDFLIP", 220); }
                else if (diry > 0) { bs = -360; add_trick("HEELFLIP", 100); }
                else if (diry < 0) { bs = 360; add_trick("IMPOSSIBLE", 200); }
                else if (dirx) { bs = 360 * dirx; add_trick("POP SHOVE-IT", 120); }
                else { bs = 360; add_trick("KICKFLIP", 100); }
            }
            if (kd & KEY_X) try_grind(kh, dirx, 0);
            {   /* ramp launch: while rolling up a ramp the ground rises each frame; when the surface then stops rising
                 * (the lip or the apex of a spine) that rise rate carries into the air with a little pop on top, so a
                 * kicker throws the skater up and forward in proportion to speed and slope, whichever way it is hit */
                float ax_ = sinf(yaw / DEG), az_ = cosf(yaw / DEG), g0x, g0z;
                float g0 = surf(sx, sz, &g0x, &g0z), g1 = surf(sx + ax_ * spd, sz + az_ * spd, &g0x, &g0z), rise = g1 - g0;
                if (spd > 0.06f && g0 > 0.12f && rise < 0.002f && lastrise > 0.008f) {
                    /* the lip gives height first: the old launch added only a little vy, so a ramp carried the board low
                     * across the park towards the middle instead of throwing it up */
                    air = 1; air_t = 0; vy = 0.06f + lastrise * 2.6f + spd * 0.55f + ((kh & KEY_A) ? 0.03f : 0);
                    if (ku & KEY_A) vy += CF.pop * 0.55f;   /* release A at any ramp lip: extra height */
                    if (vy < 0.14f) vy = 0.14f; if (vy > 0.3f) vy = 0.3f;
                    spd *= 0.9f; spin = 0; crouch = 0; crouch_t = 0; air_att = 0; air_lv = lv_t = q180_t = qtap_dir = qtap_t = 0;
                    xfer_spine = xfer_hip = xfer_done = 0;
                    for (int ri = 0; ri < PK->nramp; ri++) { const Ramp *rr = &PK->ramp[ri]; if (rr->kind == 0 && fabsf(sx - rr->x) < rr->hw + 0.6f && fabsf(sz - rr->z) < rr->hd + 0.6f) { xfer_spine = 1; break; } }
                    h_shot(0); add_trick("AIR", 25);
                }
                lastrise = rise > 0 ? rise : 0;
            }
        }
    } else {
        air_t++; lastrise = 0;
        if (air_t == 1) { air_att = 0; air_lv = 0; lv_t = 0; q180_t = 0; qtap_dir = 0; qtap_t = 0; air_spin_acc = 0; }
        if (wr_t > 0) {                                 /* wall ride: cling to the side wall and slide along it; A kicks off */
            wr_t--; dirx = 0; vy = 0.0115f; if (spd < 0.09f) spd = 0.09f; combo_pts += 5; yaw = wr_yaw; yawvis = yaw; spin = 0;
            if (wr_t == 0 || (kd & KEY_A)) { wr_t = 0; yaw = wr_side > 0 ? -90.0f : 90.0f; yawvis = yaw; vy = 0.13f; spd = 0.1f; }
        }
        if (qtap_t) qtap_t--;
        { int pdir = (kd & KEY_RIGHT) ? 1 : (kd & KEY_LEFT) ? -1 : 0; if (pdir) { if (qtap_dir == pdir && qtap_t > 0) { q180_t = 6; q180_dir = pdir; qtap_t = 0; } else { qtap_dir = pdir; qtap_t = 12; } } }
        if (q180_t) { yaw -= q180_dir * 30.0f; q180_t--; }   /* double-tap quick 180: no spin points */
        { float sbase = (vert ? CF.spin_vert : 7.0f) * CF.spin_speed;
          if (dirx && air_spin_acc < sbase) air_spin_acc = sbase;
          if (dirx) { air_spin_acc += CF.spin_build * CF.spin_speed; if (air_spin_acc > CF.spin_max * CF.spin_speed) air_spin_acc = CF.spin_max * CF.spin_speed; }
          float srate = dirx ? air_spin_acc : 0.0f;
          yaw -= dirx * srate; spin += dirx * srate; }
        yawvis += (yaw - yawvis) * 0.5f;            /* the body turns with the spin: without this a 360 looked like a skater riding straight */
        airbank += ((float)(-dirx) * 0.22f - airbank) * 0.12f;   /* a spin banks the body: from behind, that is the move you can see */
        /* Air attitude: UP levels the board, DOWN pitches it. R levels once per air (Sk8land). */
        if ((kd & KEY_R) && !air_lv) { air_lv = 1; lv_t = 24; }
        if (lv_t) { lv_t--; float step = 30.0f * CF.air_ctl; if (bs > step) bs -= step; else if (bs < -step) bs += step; else bs = 0; }
        { int free_air = !(kh & (KEY_A | KEY_B | KEY_Y)); int att_in = (free_air && (kh & KEY_UP)) ? -1 : (free_air && (kh & KEY_DOWN)) ? 1 : 0;
          air_att += ((float)att_in - air_att) * 0.18f;
          if (att_in < 0) { float step = 8.0f * CF.air_ctl; if (bs > step) bs -= step; else if (bs < -step) bs += step; else bs = 0; } }
        /* Spine and hip transfer: R in the air over a spine or in a vert pipe. */
        if ((kd & KEY_R) && !xfer_done) { if (xfer_spine) { xfer_done = 1; yaw += 180.0f; yawvis = yaw; vy += 0.04f; } else if (vert) { xfer_done = 1; xfer_hip = 1; } }
        { float gr = CF.grav; if (vert) { gr = 0.0075f; if (fabsf(vy) < 0.04f) gr = 0.0045f; } vy -= gr; }   /* vert airs hang longer so there is time for a trick */
        sy += vy;
        if (vert && !vturn_done && vy <= 0) { float h0 = yaw + spin; yaw = 180 - h0 - spin; vturn_done = 1; if (spd < 0.07f) spd = 0.07f; }   /* apex: turn round, come back down into the ramp */
        if (vert && vturn_done && spd < 0.13f) spd += 0.0015f;
        if (kd & KEY_B) {
            if ((kh & KEY_Y) && special >= 100) { add_trick("JABRONI DRIVER", 1000); special = 0; bs = 1080; flip_t = air_t; flip_n = 3; }
            else if (flip_n == 0 || air_t > flip_t + 4) {           /* first flip of the air, then B again inside the window for a double or triple */
                int add = 360, pts = 100; const char *nm = "KICKFLIP";
                if (diry > 0 && dirx) { add = -360; pts = 160; nm = "VARIAL HEELFLIP"; }
                else if (diry < 0 && dirx) { add = 360; pts = 220; nm = "HARDFLIP"; }
                else if ((kh & KEY_L) && dirx) { add = 720 * dirx; pts = 160; nm = "360 SHOVE-IT"; }
                else if (kh & KEY_L) { add = 720; pts = 250; nm = "DOUBLE KICKFLIP"; }
                else if (diry > 0) { add = -360; pts = 100; nm = "HEELFLIP"; }
                else if (diry < 0) { add = 360; pts = 200; nm = "IMPOSSIBLE"; }
                else if (dirx) { add = 360 * dirx; pts = 180; nm = "TREFLIP"; }
                if (flip_n > 0 && flip_n < 3 && air_t - flip_t < 26) {
                    char nm2[40]; flip_n++; sprintf(nm2, "%s %s", flip_n == 2 ? "DOUBLE" : "TRIPLE", nm);
                    add_trick(nm2, pts * flip_n);
                } else { flip_n = 1; add_trick(nm, pts); }
                flip_t = air_t;
                bs += add;
                if (over_obs && !did_gap) { did_gap = 1; add_trick("GAP BONUS", 500); }
            }
        }
        if ((kd & KEY_Y) && !grab) { int gi = diry > 0 ? 1 : diry < 0 ? 2 : dirx > 0 ? 3 : dirx < 0 ? 4 : vert ? 5 : 0; grab = gi + 1; add_trick(GRAB_N[gi], GRAB_P[gi]); }
        if (grab) { if (kh & KEY_Y) combo_pts += 3; else grab = 0; }
        if (kd & KEY_X) try_grind(kh, dirx, 0); else if (kh & KEY_X) try_grind(kh, dirx, 1);
        if (grind < 0) { float gx, gz; float gy = surf(sx, sz, &gx, &gz); if (sy <= gy && vy < 0) { sy = gy; land(); if (bail_t) return; } }
    }
    bs *= 0.9f;

    float fx = sinf(yaw / DEG), fz = cosf(yaw / DEG);
    if (air) { fx = sinf((yaw + spin) / DEG); fz = cosf((yaw + spin) / DEG); }
    float nx = sx + fx * spd, nz = sz + fz * spd;
    if (air && vert) { nx = sx + fx * spd * 0.4f; nz = sz + vz_air; vz_air -= (sz < 0 ? -1.0f : 1.0f) * 0.0009f; }   /* out over the lip, then back down into the transition */
    over_obs = 0;
    for (int oi = 0; oi < PK->nobs; oi++) {
        const Obst *o = &PK->obs[oi];
        int inside = nx > o->x0 - 0.2f && nx < o->x1 + 0.2f && nz > o->z0 - 0.2f && nz < o->z1 + 0.2f;
        if (inside && air && sy > o->h - 0.25f) over_obs = oi + 1;
        else if (inside && sy < o->h - 0.1f) { if (spd > 0.1f) { bail(); return; } spd = 0; nx = sx; nz = sz; }
    }
    if (nx < -(AX - 0.8f) || nx > AX - 0.8f) {
        if (air && !vert && sy > 0.35f && spd > 0.04f && wr_t == 0 && (kh & KEY_X)) { wr_t = 30; wr_side = nx > 0 ? 1 : -1; wr_yaw = cosf(yaw / DEG) >= 0 ? 0.0f : 180.0f; nx = sx; add_trick("WALL RIDE", 250); }
        else if (air && !vert && sy > 0.35f && (kd & KEY_A)) { yaw = -yaw; spin = -spin; nx = sx; vy = 0.13f; spd *= 0.9f; yawvis = yaw; add_trick("WALL PLANT", 150); }
        else { yaw = -yaw; spin = -spin; nx = sx; spd *= 0.6f; }
    }
    if (PK->qh <= 0 && fabsf(nz) >= AZ - 2.4f) { yaw = 180 - yaw; spin = -spin; nz = sz; spd *= 0.6f; }
    if (PK->qh > 0) {   /* the lip: roll up and over it to launch; flying into the wall below it turns you round */
        float az = fabsf(nz), sg = nz < 0 ? -1.0f : 1.0f;
        if (az >= AZ - 1.3f) { nz = sg * (AZ - 1.3f); if (!air) spd *= 0.5f; }
        if (!air && fabsf(sz) < AZ - 2.2f && az >= AZ - 2.2f) {
            air = 1; air_t = 0; vert = 1; vturn_done = 0; sy = PK->qh; spin = 0; yawvis = yaw; nz = sg * (AZ - 2.22f);
            vy = 0.075f + spd * CF.lip_launch + ((ku & KEY_A) ? CF.pop * 0.55f : 0.0f); if (vy > 0.2f) vy = 0.2f;
            crouch_t = 0; air_att = 0; air_lv = lv_t = q180_t = qtap_dir = qtap_t = 0; xfer_spine = xfer_done = 0;
            vz_air = sg * (0.012f + spd * 0.1f);
            if (kd & KEY_X) { sx = nx; sz = nz; if (try_grind(kh, dirx, 0)) return; }   /* a fresh Z at the lip: grind the coping instead of flying off it; a held Z used to re-stick it after a drop-in */
        } else if (air && !vert && az >= AZ - 2.2f && sy < PK->qh - 0.2f) {
            /* Airborne into the ramp below the lip. This used to reverse the heading, which threw the skater back towards
             * the middle of the level with the trick still running (the owner: "it wants to push you towards the centre
             * if you try and do a trick while crouching going towards the vert ramp"). Ride the transition instead: the
             * wall turns the flight into a vert air and the normal apex brings it back down the same wall. */
            nz = sg * (AZ - 2.25f);
            if (sg * cosf(yaw / DEG) > -0.2f) { vert = 1; vturn_done = 0; vz_air = sg * 0.006f; if (vy < 0.02f) vy = 0.02f; spd *= 0.9f; }
            else spd *= 0.7f;
        }
    }
    sx = nx; sz = nz;
    { float zl = AZ - 1.2f; if (sz < -zl) sz = -zl; if (sz > zl) sz = zl; }
    if (air && vert && sy > 0 && fabsf(sz) < (PK->qh > 0 ? AZ - 4.2f : 12.0f)) vert = 0;
    for (int i = 0; i < 7; i++) if (!((letters >> i) & 1)) {
        float dx = PK->let[i][0] - sx, dz = PK->let[i][2] - sz, dy = PK->let[i][1] - (sy + 1.0f);
        if (dx * dx + dz * dz + dy * dy < 1.3f) { letters |= 1 << i; score += 500; h_blip(1500, 0); say("SKATER LETTER!"); }
    }
}

/* ---------------------------------------------------------------- 3D scene */
static int order[320];
static void sort_prims(void)
{
    for (int i = 0; i < nprim; i++) order[i] = i;
    for (int i = 1; i < nprim; i++) {                    // insertion sort, far to near
        int k = order[i], j = i - 1;
        Prim *pk = &prim[k]; float kx = (pk->x0 + pk->x1) * 0.5f - camx, kz = (pk->z0 + pk->z1) * 0.5f - camz, kd2 = kx * kx + kz * kz;
        while (j >= 0) { Prim *pj = &prim[order[j]]; float jx = (pj->x0 + pj->x1) * 0.5f - camx, jz = (pj->z0 + pj->z1) * 0.5f - camz; if (jx * jx + jz * jz >= kd2) break; order[j + 1] = order[j]; j--; }
        order[j + 1] = k;
    }
}
static void draw_skater(void)
{
    float yw = yawvis / DEG;
    u16 pants = uc((CF.pants & 1) ? 40 : 36, 52, (CF.pants & 2) ? 96 : 70);
    u16 shirt = uc(150, 52 + (CF.top % 4) * 26, 60 + (CF.top % 5) * 20);
    u16 skin = uc(232 - CF.skin * 12, 190 - CF.skin * 10, 158 - CF.skin * 8);
    int tony = CAMP_N != 0;          /* Glorified Crew: white polo, black slacks, dark hair, heavy build */
    unsigned char hair_r = 26, hair_g = 20, hair_b = 16, gold = 0; float fat = 1.0f;
    if (tony) {   /* Glorified Crew: Tony white polo; Junior brown cardigan; Paulie blue tracksuit; Chris black leather; Vito mint polo */
        static const unsigned char LK[5][12] = { { 14, 14, 20, 236, 236, 240, 226, 182, 150, 26, 20, 16 }, { 28, 28, 34, 112, 88, 64, 224, 176, 144, 190, 190, 196 },
            { 24, 64, 176, 24, 64, 176, 224, 176, 144, 18, 18, 24 }, { 40, 64, 120, 24, 24, 30, 224, 176, 144, 24, 16, 16 }, { 200, 184, 136, 160, 232, 200, 216, 160, 120, 56, 40, 32 } };
        static const float FAT[5] = { 1.0f, 0.85f, 0.75f, 0.9f, 1.15f }; const unsigned char *q = LK[skater_sel % 5]; fat = FAT[skater_sel % 5];
        pants = uc(q[0], q[1], q[2]); shirt = uc(q[3], q[4], q[5]); skin = uc(q[6], q[7], q[8]); hair_r = q[9]; hair_g = q[10]; hair_b = q[11]; gold = 1; }
    u16 deck = uc(200, 60, 160);
    float base = sy;
    float sidex = cosf(yw) * 0.13f, sidez = -sinf(yw) * 0.13f;
    float fwx = sinf(yw), fwz = cosf(yw);
    /* The board rolls with the flip (bs counts the degrees, and it used to be scored and then never drawn), and the
     * bright underside passes over the dark grip so a kickflip reads from behind. */
    float roll = bs / DEG;
    float blift = 0.0f;                                                 /* the board rides up under the tucked feet */
    /* The shadow is the cue that he is off the ground at all: from the chase camera an air and a stand look the same,
     * because the camera follows his height. On the ground it hugs the board; in the air it stays on the floor and
     * shrinks, so the gap between board and shadow is the height. */
    {   float gx, gz, gy = surf(sx, sz, &gx, &gz), h = base - gy;
        if (h > 0.04f) {
            float sh = 0.18f - h * 0.040f; if (sh < 0.07f) sh = 0.07f;
            obox(sx, gy + 0.012f, sz, sh * 1.4f, 0.004f, sh * 2.0f, yw, uc(62, 60, 66));
        }
    }
    obox_t(sx, base + 0.1f + blift, sz, 0.135f, 0.022f, 0.4f, yw, 0.0f, 0.0f, roll, 0.0f, deck);                              // deck
    obox_t(sx, base + 0.122f + blift, sz, 0.12f, 0.01f, 0.37f, yw, 0.0f, 0.0f, roll, 0.0f, uc(28, 28, 34));                  // grip tape
    obox_t(sx, base + 0.088f + blift, sz, 0.11f, 0.01f, 0.34f, yw, 0.0f, 0.0f, roll, 0.0f, uc(244, 214, 96));               // underside graphic
    obox(sx + sidex * 2.1f, base + 0.05f + blift, sz + sidez * 2.1f, 0.1f, 0.055f, 0.3f, yw, uc(240, 238, 220));   // wheels
    obox(sx - sidex * 2.1f, base + 0.05f + blift, sz - sidez * 2.1f, 0.1f, 0.055f, 0.3f, yw, uc(240, 238, 220));
    /* The knees bend. Off the board they come up (tight on a flip), in a crouch they load, and on a grab they pull in;
     * the leg is two boxes so the bend is on screen, not just a shorter post. */
    float leg = crouch ? 0.34f : (grab ? 0.42f : 0.62f);
    float knee = crouch ? 0.09f : 0.0f;
    if (air) {
        float tuck = fabsf(bs) > 12.0f ? 0.34f : (vert ? 0.20f : 0.24f);
        if (grab) tuck = 0.30f;
        if (air_t < 4) tuck *= air_t * 0.25f;                       /* the legs come up over the first frames */
        leg = 0.62f - tuck;
        blift = tuck;                                               /* the hips stay where they were and the board comes to the feet */
        knee = 0.08f + tuck * 0.45f;
    }
    {   float calf = leg * 0.48f, thigh = leg - calf, ky = base + 0.13f + blift + calf;
        obox(sx + sidex, base + 0.13f + blift, sz + sidez, 0.075f, calf, 0.09f, yw, pants);
        obox(sx - sidex, base + 0.13f + blift, sz - sidez, 0.075f, calf, 0.09f, yw, pants);
        obox(sx + sidex + fwx * knee, ky, sz + sidez + fwz * knee, 0.075f, thigh, 0.09f, yw, pants);
        obox(sx - sidex + fwx * knee, ky, sz - sidez + fwz * knee, 0.075f, thigh, 0.09f, yw, pants);
    }
    float hip = base + 0.13f + leg + blift;
    /* A body in the air is not a body standing still: it leans back on the way up and forward on the way down, and
     * it loads forward in a crouch. */
    float lean = 0.0f;
    if (air) lean = (vy > 0.004f ? -0.20f : 0.24f) + air_att * 0.18f;
    else if (crouch) lean = 0.14f;
    float bankv = air ? airbank : 0.0f;
    obox_t(sx, hip, sz, tony ? 0.2f + 0.055f * fat : 0.21f, 0.52f, tony ? 0.12f + 0.04f * fat : 0.135f, yw, lean, bankv, 0.0f, 0.0f, shirt);   // torso (heavier for Tony)
    if (tony && fat > 0.95f) obox_t(sx + fwx * lean * 0.10f + cosf(yw) * bankv * 0.10f, hip + 0.10f, sz + fwz * lean * 0.10f - sinf(yw) * bankv * 0.10f, 0.27f, 0.22f, 0.175f, yw, lean, bankv, 0.0f, 0.0f, shirt);   // belly
    float armup = air ? (vert ? 0.30f : 0.24f) : (bail_t ? 0.0f : 0.02f);
    float sw = sinf(air_t * 0.8f) * 0.02f;
    float ax = fwx * lean * 0.18f + cosf(yw) * bankv * 0.18f, az2 = fwz * lean * 0.18f - sinf(yw) * bankv * 0.18f;
    obox(sx + cosf(yw) * 0.31f + sw + ax, hip - 0.1f + armup, sz - sinf(yw) * 0.31f + az2, 0.06f, 0.46f, 0.075f, yw, shirt);
    obox(sx - cosf(yw) * 0.31f - sw + ax, hip - 0.1f + armup, sz + sinf(yw) * 0.31f + az2, 0.06f, 0.46f, 0.075f, yw, shirt);
    float head = hip + 0.52f;
    float hx2 = fwx * lean * 0.52f + cosf(yw) * bankv * 0.52f, hz2 = fwz * lean * 0.52f - sinf(yw) * bankv * 0.52f;   /* the head rides on the leaned, banked torso */
    obox(sx + hx2, head, sz + hz2, 0.105f, 0.11f, 0.105f, yw, skin);
    obox(sx + hx2 * 1.2f, head + 0.11f, sz + hz2 * 1.2f, 0.11f, 0.1f, 0.11f, yw, tony ? uc(hair_r, hair_g, hair_b) : uc(30 + CF.hairc * 12, 24 + CF.hairc * 10, 20));   // hair
    if (gold) obox(sx + hx2 * 0.9f, hip + 0.47f, sz + hz2 * 0.9f, 0.13f, 0.03f, 0.1f, yw, uc(250, 200, 40));   // gold chain
}
static void draw_letters(void)
{
    for (int i = 0; i < 7; i++) if (!((letters >> i) & 1)) {
        float b = sinf(i * 1.7f + air_t * 0.05f) * 0.16f;
        float a = (float)i * 0.9f + (float)score * 0.01f;
        obox(PK->let[i][0], PK->let[i][1] + b, PK->let[i][2], 0.26f, 0.5f, 0.08f, a, uc(255, 214, 40));
    }
}
static void render(void)
{
    float d = yaw - camyaw; while (d > 180) d -= 360; while (d < -180) d += 360;
    if (air || grind >= 0 || spd >= 0.02f) camyaw += d * (air ? 0.035f : 0.06f);   /* slow air lag; no swing while standing still */
    float a = camyaw / DEG, ca = cosf(a), sa = sinf(a);
    float cd = AX > 20 ? 6.6f : 5.4f; cam_spd += (spd - cam_spd) * 0.05f; cd *= 1.0f + cam_spd * 1.2f;
    float cgx, cgz, cgy = surf(sx, sz, &cgx, &cgz), above = air ? sy - cgy : 0.0f; if (above < 0) above = 0;
    float cht = AX > 20 ? 3.5f : 2.9f, back = 0.0f; if (air && above > 0.6f) { float big = above - 0.6f; if (big > 2.0f) big = 2.0f; back = big * 0.4f; cht += big * 0.35f; }
    camx = sx - sa * (cd + back); camz = sz - ca * (cd + back); camy = sy * 0.55f + cht;
    float aim = 1.0f; if (air) { float tilt = above * 0.12f; if (tilt > 0.6f) tilt = 0.6f; aim -= tilt; if (aim < 0.2f) aim = 0.2f; }
    float tx = sx - camx, ty = sy + aim - camy, tz = sz - camz;
    float dl = sqrtf(tx * tx + ty * ty + tz * tz); if (dl < 0.2f) dl = 0.2f;
    Fx = tx / dl; Fy = ty / dl; Fz = tz / dl;
    Rx = -Fz; Ry = 0; Rz = Fx; float rl = sqrtf(Rx * Rx + Rz * Rz); if (rl < 1e-4f) { Rx = 1; Rz = 0; rl = 1; }
    Rx /= rl; Rz /= rl;
    Ux = Ry * Fz - Rz * Fy; Uy = Rz * Fx - Rx * Fz; Uz = Rx * Fy - Ry * Fx;

    const Park *K = PK;
    u16 sky0 = uc(K->sky0[0], K->sky0[1], K->sky0[2]), sky1 = uc(K->sky1[0], K->sky1[1], K->sky1[2]);
    u16 gnd = shade(uc(K->slab[0], K->slab[1], K->slab[2]), 22);
    int hor = Uy > 0.02f ? CYS + (int)(Fy * FOC / Uy) : -1;
    if (hor < -40) hor = -40;
    for (int y = 0; y < RH; y++) {
        u16 *row = fb3 + y * RW;
        if (y < hor) { int t = hor > 0 ? (y * 32) / hor : 0; u16 c = (t < 16) ? shade(sky0, 20 + t) : shade(sky1, 24 + (t - 16)); for (int x = 0; x < RW; x++) row[x] = c; }
        else { int t = RH > hor ? ((y - hor) * 20) / (RH - hor) : 0; u16 c = shade(gnd, 22 - t / 2); for (int x = 0; x < RW; x++) row[x] = c; }
    }
    sort_prims();
    for (int i = 0; i < nprim; i++) draw_prim(&prim[order[i]]);
    draw_letters();
    draw_skater();
}

/* ---------------------------------------------------------------- HUD and compose */
#include "../../w3soft/source/font_data.h"
static void px2(int x, int y, u16 c) { if ((unsigned)x < 320 && (unsigned)y < 240) outb[y * 320 + x] = c; }
static void rect_(int x, int y, int w, int h, u16 c) { for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) px2(i, j, c); }
static void text(int x, int y, const char *s, u16 c) { for (; *s; s++, x += 8) { int ch = (u8)*s; if (ch >= 'a' && ch <= 'z') ch -= 32; if (ch <= 32 || ch > 127) continue; const u8 *g = font_bin + (ch - 32) * 64; for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) if (g[j * 8 + i]) px2(x + i, y + j, c); } }
static int tlen(const char *s) { int n = 0; while (s[n]) n++; return n; }
static void itoa_(char *b, int v) { char t[12]; int n = 0, neg = v < 0; if (neg) v = -v; do { t[n++] = '0' + v % 10; v /= 10; } while (v); int o = 0; if (neg) b[o++] = '-'; while (n) b[o++] = t[--n]; b[o] = 0; }
static void hud(void)
{
    u16 gold = uc(255, 216, 60), wh = uc(238, 238, 242), gr = uc(130, 134, 148), dim = uc(70, 74, 86);
    char b[64];
    rect_(0, 192, 320, 48, uc(8, 10, 18));
    rect_(0, 192, 320, 1, uc(40, 220, 90));
    text(4, 192, CF.title, gold);
    if (timer > 0) { int sec = timer / 60; sprintf(b, "%d:%02d", sec / 60, sec % 60); text(316 - tlen(b) * 8, 192, b, timer < 600 ? uc(250, 70, 70) : wh); }
    else text(316 - 8 * 8, 192, "TIME UP", uc(250, 70, 70));
    sprintf(b, "SCORE %d", score); text(4, 200, b, wh);
    if (sw) text(256, 208, "SWITCH", gold);
    /* special meter beside the score */
    rect_(150, 202, 100, 6, uc(20, 22, 30)); rect_(151, 203, special, 4, special >= 100 ? uc(255, 210, 40) : uc(50, 110, 210));
    text(256, 200, special >= 100 ? "SPECIAL!" : "SPECIAL", special >= 100 ? gold : dim);
    if (combo_n) { char cb[96]; snprintf(cb, sizeof cb, "%d x %d  %s", combo_pts, combo_n, combo_str); text(4, 208, cb, uc(120, 240, 130)); }
    else if (msg_t) text(4, 208, msg, wh);
    else if (grind >= 0 || manual) { int bb = 150 + (int)((grind >= 0 ? gbal : mbal) * 50); sprintf(b, "%s - BALANCE", grind >= 0 ? GRIND_N[gtype] : "MANUAL"); text(4, 208, b, wh); rect_(150, 209, 110, 5, uc(22, 24, 32)); rect_(bb - 2, 207, 4, 9, fabsf(grind >= 0 ? gbal : mbal) > 0.7f ? uc(250, 70, 70) : uc(80, 230, 120)); }
    for (int i = 0; i < 3; i++) {
        const Goal *g = &PK->goal[i]; int ok = goal_ok(i);
        if (g->type == 0) sprintf(b, "%s SCORE %d", ok ? "DONE:" : "GOAL:", CF.goal ? CF.goal : g->val);
        else sprintf(b, "%s %s", ok ? "DONE:" : "GOAL:", g->text);
        b[39] = 0;
        text(4, 216 + i * 8, b, ok ? uc(110, 235, 130) : (i == 0 ? wh : gr));
    }
    if (finished) { rect_(40, 80, 240, 70, uc(10, 12, 22)); rect_(40, 80, 240, 2, gold); text(160 - 28, 86, "TIME UP", gold); sprintf(b, "SCORE %d", score); text(160 - tlen(b) * 4, 100, b, wh);
        int gc = 0; for (int k = 0; k < 3; k++) if (goal_ok(k)) gc++; sprintf(b, "GOALS %d OF 3", gc); text(160 - tlen(b) * 4, 114, b, gc ? gold : wh);
        const char *nx = (CAMP_N && (CAR.goals[CAMP_I] & 7) && CAMP_I + 1 < CAMP_N) ? "A NEXT LEVEL   B TITLE" : "A AGAIN   B TITLE"; text(160 - tlen(nx) * 4, 132, nx, uc(160, 162, 176)); }
    /* letter slots, drawn over the scene */
    for (int i = 0; i < 7; i++) {
        char s[2] = { LWORD[i], 0 };
        u16 c = (letters >> i) & 1 ? gold : uc(50, 54, 66);
        rect_(6 + i * 12, 100, 10, 12, uc(10, 12, 20)); text(7 + i * 12, 102, s, c);
    }
}
static void compose(void)
{
    for (int y = 0; y < RH; y++) { const u16 *s = fb3 + y * RW; u16 *d0 = outb + (y * 2) * 320, *d1 = d0 + 320; for (int x = 0; x < RW; x++) { u16 c = s[x]; d0[x * 2] = d0[x * 2 + 1] = d1[x * 2] = d1[x * 2 + 1] = c; } }
    hud();
}

/* ---------------------------------------------------------------- title screen + menu */
static void text2(int x, int y, const char *s, u16 c) { for (; *s; s++, x += 16) { int ch = (u8)*s; if (ch >= 'a' && ch <= 'z') ch -= 32; if (ch <= 32 || ch > 127) continue; const u8 *g = font_bin + (ch - 32) * 64; for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) if (g[j * 8 + i]) rect_(x + i * 2, y + j * 2, 2, 2, c); } }
static void n64_credits(void)
{
    unsigned prev = h_keys();
    for (;;) {
        rect_(0, 0, 320, 240, uc(8, 8, 14));
        text2(160 - 12 * 8, 18, "GLORIFIED CREW", uc(255, 216, 60));
        const char *L[] = { "TONY SOPRANO PRO SKATER", "FOUR NEIGHBOURHOODS, ONE BOARD", "NORTH CALDWELL - SATRIALE'S", "BADA BING - WASTE MANAGEMENT", "AN UNOFFICIAL FAN PARODY", "NOT AFFILIATED WITH HBO", "MADE WITH NOTAREAL GAME STUDIO", "A / B / START: BACK" };
        for (int i = 0; i < 8; i++) text(160 - tlen(L[i]) * 4, 50 + i * 16, L[i], i > 5 ? uc(120, 120, 132) : uc(220, 220, 228));
        h_present(outb);
        unsigned kh = h_keys(), kd = kh & ~prev; prev = kh;
        if (kd & (KEY_A | KEY_B | KEY_START)) return;
    }
}
static void n64_title(void)
{
    int sel = 0, level = CAMP_I; unsigned prev = h_keys(); int nit = CAMP_N ? 4 : 3, last = nit - 1;
    if (CAMP_N && level >= car_unlocked()) level = 0;
    for (;;) {
        unsigned kh = h_keys(), kd = kh & ~prev; prev = kh; int ul = CAMP_N ? car_unlocked() : 1;
        if (kd & KEY_UP) sel = (sel + nit - 1) % nit;
        if (kd & KEY_DOWN) sel = (sel + 1) % nit;
        if (sel == 1 && CAMP_N) { if (kd & KEY_LEFT) level = (level + ul - 1) % ul; if (kd & KEY_RIGHT) level = (level + 1) % ul; }
        if (sel == 2 && CAMP_N) { if (kd & KEY_LEFT) skater_sel = (skater_sel + 4) % 5; if (kd & KEY_RIGHT) skater_sel = (skater_sel + 1) % 5; if (kd & (KEY_LEFT | KEY_RIGHT)) car_save(); }
        if (kd & (KEY_A | KEY_START)) { if (sel == last) { n64_credits(); sel = 0; continue; } if (sel == 2 && CAMP_N) continue; CAMP_I = level; return; }
        for (int y = 0; y < 240; y++) {
            int r = 4 + y / 26, g = 3 + y / 40, b = 18 + y / 34;
            if (y > 150) { r += (y - 150) / 6; g += (y - 150) / 10; b -= (y - 150) / 16; }
            if (r > 31) r = 31; if (g > 31) g = 31; if (b < 0) b = 0;
            rect_(0, y, 320, 1, uc(r * 8, g * 8, b * 8));
        }
        for (int i = 0; i < 12; i++) {
            int x = i * 28 - 8, h = 22 + ((i * 37) % 6) * 9;
            rect_(x, 150 - h, 26, h, uc(12, 12, 18));
            for (int wy = 150 - h + 5; wy < 146; wy += 9) for (int wx = x + 4; wx < x + 22; wx += 7) if (((wx + wy + i) % 3) == 0) rect_(wx, wy, 3, 4, uc(120, 88, 24));
        }
        rect_(0, 150, 320, 90, uc(20, 20, 26));
        for (int x = 0; x < 320; x += 40) rect_(x, 214, 20, 2, uc(84, 84, 70));
        text2(160 - 12 * 8, 20, "TONY SOPRANO", uc(238, 238, 242));
        text2(160 - 10 * 8, 42, "PRO SKATER", uc(255, 216, 60));
        rect_(80, 68, 160, 2, uc(255, 216, 60));
        text(160 - tlen("GLORIFIED CREW") * 4, 76, "GLORIFIED CREW", uc(200, 110, 60));
        char b[64];
        for (int i = 0; i < nit; i++) {
            int y = 100 + i * 16;
            if (i == sel) { rect_(60, y - 3, 200, 14, uc(46, 30, 62)); rect_(60, y - 3, 3, 14, uc(255, 216, 60)); }
            if (i == 0) strcpy(b, "START GAME");
            else if (i == 1) { sprintf(b, "LEVEL %d: %s", CAMP_N ? level + 1 : 1, (CAMP_N && CAMP[level][0]) ? (const char *)CAMP[level] : "QUARRY PLAZA"); }
            else if (i == 2 && CAMP_N) { static const char *SN[5] = { "TONY", "JUNIOR", "PAULIE", "CHRIS", "VITO" }; sprintf(b, "SKATER: %s", SN[skater_sel % 5]); }
            else strcpy(b, "CREDITS");
            text(160 - tlen(b) * 4, y, b, i == sel ? uc(238, 238, 242) : uc(150, 152, 166));
            
        }
        if (CAMP_N) { char hb[40]; sprintf(hb, "LEVEL %d BEST %u   GOALS %d OF 3", level + 1, CAR.hi[level], (CAR.goals[level] & 1) + ((CAR.goals[level] >> 1) & 1) + ((CAR.goals[level] >> 2) & 1)); text(160 - tlen(hb) * 4, 162, hb, uc(255, 216, 60)); }
        if (CAR.ending) text(160 - tlen("ALL FOUR NEIGHBOURHOODS CLEARED") * 4, 190, "ALL FOUR NEIGHBOURHOODS CLEARED", uc(255, 216, 60));
        text(160 - tlen("UP/DOWN   LEFT/RIGHT   A GO") * 4, 176, "UP/DOWN   LEFT/RIGHT   A GO", uc(160, 160, 170));
        if (!CAR.ending) text(160 - tlen("LETTERS - COMBOS - GOALS") * 4, 190, "LETTERS - COMBOS - GOALS", uc(110, 112, 124));
        text(160 - tlen("NOTAREAL GAME STUDIO 2026") * 4, 208, "NOTAREAL GAME STUDIO 2026", uc(170, 150, 90));
        h_present(outb);
    }
}

/* the pause page: the pad layout and the coach's seven move cards (SKCH), so nothing about the controls is printed on the play screen.
 * START or A resumes, B quits to the title. Returns 1 to quit to the title. */
static int n64_pause(void)
{
    static const char *PAD[] = { "A OLLIE (UP: NOLLIE)  B FLIP", "Z GRIND / LIP TRICK / WALL RIDE", "MANUAL: C-DOWN + UP/DOWN", "OR TAP D-PAD UP/DOWN", "C-UP: GRAB (STICK PICKS IT)", "L OR R: REVERT (VERT LANDING)", "STICK: STEER, SPIN, DOWN BRAKES", "FULL SPECIAL: C-UP + B/Z/C-DN" };
    unsigned prev = h_keys(); int page = 0;
    for (;;) {
        unsigned kh = h_keys(), kd = kh & ~prev; prev = kh;
        if (kd & (KEY_START | KEY_A)) return 0;
        if (kd & KEY_B) return 1;
        if (kd & (KEY_L | KEY_R)) page ^= 1;
        compose();
        rect_(20, 14, 280, 196, uc(10, 12, 22)); rect_(20, 14, 280, 3, uc(255, 216, 60));
        text(160 - tlen("PAUSED") * 4, 22, "PAUSED", uc(255, 216, 60));
        if (page == 0) { for (int i = 0; i < 8; i++) text(36, 46 + i * 14, PAD[i], uc(225, 228, 238)); }
        else { for (int i = 0; i < 7; i++) { char b[64]; snprintf(b, sizeof b, "%s: %s", COACH[i].name, COACH[i].combo); text(36, 46 + i * 16, b, uc(225, 228, 238)); } }
        text(160 - tlen("L/R PAGE   START RESUME   B QUIT") * 4, 196, "L/R PAGE   START RESUME   B QUIT", uc(150, 152, 166));
        h_present(outb);
    }
}

/* ---------------------------------------------------------------- entry point */
void sk_run(void)
{
    load_cfg(); load_campaign(); load_coach(); car_load();
    CAMP_I = 0;
    for (;;) {                       /* title -> run -> (START) -> title ... never returns: main() returning halts the console */
        n64_title();
        reset_run();
        unsigned prevk = h_keys();   /* START that chose "Start game" is still held: it must not count as a new press */
        for (;;) {
            unsigned kh = h_keys(), kd = kh & ~prevk, ku = prevk & ~kh; prevk = kh;
            if (quit_title) { quit_title = 0; break; }
            if (kd & KEY_START) { if (n64_pause()) break; prevk = h_keys(); continue; }   /* START pauses; the controls and the move cards live there, not on the HUD */
            step(kh, kd, ku);
            render();
            compose();
            h_present(outb);
        }
    }
}
